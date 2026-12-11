/*
 * task_eeprom.c
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 *
 * Emulación de EEPROM en la Flash interna del STM32F103RB.
 *
 * Se reserva la última página de la Flash (página 127, 1 KB, en 0x0801FC00)
 * para guardar la configuración: la última receta usada y las recetas de
 * usuario. El linker (STM32F103RBTX_FLASH.ld) se achicó a 127 KB para que
 * el programa nunca ocupe esa página.
 *
 *  - Lectura: la Flash está mapeada en memoria, se lee con un memcpy.
 *  - Escritura: borrar la página y programar de a media palabra (16 bits).
 *    Mientras la Flash se borra/programa el núcleo queda detenido
 *    (~20-40 ms por borrado de página), por eso:
 *      * sólo se graba si hubo cambios (también cuida la vida útil:
 *        ~10.000 ciclos de borrado),
 *      * se espera DEL_EE_WRITE_DELAY_MS desde el último cambio para
 *        agrupar varios cambios en una sola grabación,
 *      * nunca se graba mientras el horno está calentando: la grabación
 *        ocurre al iniciar la cocción o al guardar una receta.
 *
 * Requisitos: 8.1, 8.2
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"
#include <string.h>
#include <stddef.h>

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"
#include "task_system_attribute.h"
#include "task_system_interface.h"
#include "task_eeprom_interface.h"

/********************** macros and definitions *******************************/
#ifndef FLASH_STORE_ADDR	/* La simulación en PC (test_pc) la redefine */
#define FLASH_STORE_ADDR		(0x0801FC00ul)	/* Página 127 (última) */
#endif
#define FLASH_STORE_PAGE_SIZE	(1024ul)

#define EEPROM_MAGIC			(0x48A5u)		/* 'H'orno */
#define EEPROM_VERSION			(1u)

#define DEL_EE_WRITE_DELAY_MS	(2000ul)

/********************** internal data declaration ****************************/
typedef struct	/* Sin relleno: 24 bytes, alineado a 16 bits */
{
	uint16_t	magic;
	uint8_t		version;
	uint8_t		checksum;
	recipe_t	last;
	recipe_t	recipes[SYS_RECIPE_QTY];
} eeprom_image_t;

/* Se programa de a media palabra: el tamaño tiene que ser par */
_Static_assert(0 == (sizeof(eeprom_image_t) % 2u), "eeprom_image_t debe tener tamaño par");

typedef enum {ST_EE_LOAD,		/* Lee la configuración al arrancar */
			  ST_EE_IDLE,		/* Espera cambios */
			  ST_EE_WAIT_WRITE	/* Hubo cambios: espera y graba */
			  } task_eeprom_st_t;

typedef struct
{
	uint32_t			tick;
	task_eeprom_st_t	state;
	bool				dirty;		/* Hay cambios sin guardar */
	bool				valid;
	eeprom_image_t		image;		/* Copia en RAM */
} task_eeprom_dta_t;

/********************** internal functions declaration ***********************/
static uint8_t image_checksum(const eeprom_image_t *p_img);
static void image_defaults(eeprom_image_t *p_img);
static bool flash_write_image(const eeprom_image_t *p_img);

/********************** internal data definition *****************************/
const char *p_task_eeprom 	= "Task EEPROM (Internal Flash emulation)";
const char *p_task_eeprom_	= "Non-Blocking Code (except page erase)";

static task_eeprom_dta_t task_eeprom_dta;

/********************** external functions definition ************************/
void task_eeprom_init(void *parameters)
{
	task_eeprom_dta_t *p = &task_eeprom_dta;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_eeprom_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_eeprom), p_task_eeprom);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_eeprom), p_task_eeprom_);

	p->tick = 0;
	p->state = ST_EE_LOAD;
	p->dirty = false;
	p->valid = false;
	image_defaults(&p->image);
}

void task_eeprom_update(void *parameters)
{
	task_eeprom_dta_t *p = &task_eeprom_dta;
	eeprom_image_t stored;

	if (0 < p->tick)
		p->tick--;

	switch (p->state)
	{
		case ST_EE_LOAD:
			/* La Flash se lee como memoria común */
			memcpy(&stored, (const void *)FLASH_STORE_ADDR, sizeof(eeprom_image_t));

			if ((EEPROM_MAGIC == stored.magic) &&
				(EEPROM_VERSION == stored.version) &&
				(image_checksum(&stored) == stored.checksum))
			{
				memcpy(&p->image, &stored, sizeof(eeprom_image_t));
				p->valid = true;
			}
			/* Si la página está borrada (0xFF...) quedan los valores por defecto */

			put_event_task_system(EV_SYS_CFG_LOADED);
			p->state = ST_EE_IDLE;
			break;

		case ST_EE_IDLE:
			if (p->dirty)
			{
				p->tick = DEL_EE_WRITE_DELAY_MS;
				p->state = ST_EE_WAIT_WRITE;
			}
			break;

		case ST_EE_WAIT_WRITE:
			if (0 == p->tick)
			{
				p->dirty = false;
				p->image.magic = EEPROM_MAGIC;
				p->image.version = EEPROM_VERSION;
				p->image.checksum = image_checksum(&p->image);

				if (flash_write_image(&p->image))
					p->valid = true;

				p->state = ST_EE_IDLE;
			}
			break;

		default:
			p->state = ST_EE_IDLE;
			break;
	}
}

void task_eeprom_get_last(recipe_t *p_recipe)
{
	*p_recipe = task_eeprom_dta.image.last;
}

void task_eeprom_set_last(const recipe_t *p_recipe)
{
	if (0 != memcmp(&task_eeprom_dta.image.last, p_recipe, sizeof(recipe_t)))
	{
		task_eeprom_dta.image.last = *p_recipe;
		task_eeprom_dta.dirty = true;
	}
}

bool task_eeprom_get_recipe(uint32_t index, recipe_t *p_recipe)
{
	if (SYS_RECIPE_QTY <= index)
		return false;

	*p_recipe = task_eeprom_dta.image.recipes[index];
	return true;
}

bool task_eeprom_set_recipe(uint32_t index, const recipe_t *p_recipe)
{
	if (SYS_RECIPE_QTY <= index)
		return false;

	if (0 != memcmp(&task_eeprom_dta.image.recipes[index], p_recipe, sizeof(recipe_t)))
	{
		task_eeprom_dta.image.recipes[index] = *p_recipe;
		task_eeprom_dta.dirty = true;
	}
	return true;
}

bool task_eeprom_is_valid(void)
{
	return task_eeprom_dta.valid;
}

/********************** internal functions definition ************************/
/* Borra la página reservada y programa la imagen de a 16 bits */
static bool flash_write_image(const eeprom_image_t *p_img)
{
	FLASH_EraseInitTypeDef erase = {0};
	uint32_t page_error = 0;
	const uint16_t *p_half = (const uint16_t *)p_img;
	uint32_t i;
	bool ok = true;

	HAL_FLASH_Unlock();

	erase.TypeErase = FLASH_TYPEERASE_PAGES;
	erase.PageAddress = FLASH_STORE_ADDR;
	erase.NbPages = 1;
	if (HAL_OK != HAL_FLASHEx_Erase(&erase, &page_error))
		ok = false;

	for (i = 0; ok && (i < (sizeof(eeprom_image_t) / 2ul)); i++)
	{
		if (HAL_OK != HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD,
										FLASH_STORE_ADDR + (2ul * i), p_half[i]))
			ok = false;
	}

	HAL_FLASH_Lock();

	/* Verificación */
	if (ok)
		ok = (0 == memcmp((const void *)FLASH_STORE_ADDR, p_img, sizeof(eeprom_image_t)));

	return ok;
}

static uint8_t image_checksum(const eeprom_image_t *p_img)
{
	const uint8_t *p_byte = (const uint8_t *)&p_img->last;
	uint32_t i, len = sizeof(eeprom_image_t) - offsetof(eeprom_image_t, last);
	uint8_t sum = 0;

	for (i = 0; i < len; i++)
		sum += p_byte[i];

	return (uint8_t)(~sum);
}

static void image_defaults(eeprom_image_t *p_img)
{
	uint32_t i;
	/* Recetas de ejemplo: pizza, pan, carne, merengue */
	static const recipe_t recipes[SYS_RECIPE_QTY] = {
		{220, 15, HEAT_TOP | HEAT_BOTTOM},
		{200, 35, HEAT_BOTTOM},
		{180, 60, HEAT_TOP | HEAT_BOTTOM | HEAT_FAN},
		{100, 90, HEAT_BOTTOM | HEAT_FAN}
	};

	p_img->magic = EEPROM_MAGIC;
	p_img->version = EEPROM_VERSION;
	p_img->last.temp_c = SYS_TEMP_DEFAULT_C;
	p_img->last.time_min = SYS_TIME_DEFAULT_MIN;
	p_img->last.heat_mode = HEAT_TOP | HEAT_BOTTOM;
	for (i = 0; i < SYS_RECIPE_QTY; i++)
		p_img->recipes[i] = recipes[i];
	p_img->checksum = image_checksum(p_img);
}

/********************** end of file ******************************************/
