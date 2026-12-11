/*
 * task_eeprom_interface.h
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 *
 * Emulación de EEPROM en la Flash interna (última página).
 */

#ifndef TASK_EEPROM_INTERFACE_H_
#define TASK_EEPROM_INTERFACE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdint.h>
#include <stdbool.h>
#include "task_system_attribute.h"	/* recipe_t */

/********************** external functions declaration ***********************/
/* Última configuración usada (se recupera al arrancar, req. 8.2) */
extern void task_eeprom_get_last(recipe_t *p_recipe);
extern void task_eeprom_set_last(const recipe_t *p_recipe);

/* Recetas de usuario (req. 8.1 y 7.4) */
extern bool task_eeprom_get_recipe(uint32_t index, recipe_t *p_recipe);
extern bool task_eeprom_set_recipe(uint32_t index, const recipe_t *p_recipe);

/* true si la imagen se leyó bien de la Flash (false = valores por defecto) */
extern bool task_eeprom_is_valid(void);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_EEPROM_INTERFACE_H_ */

/********************** end of file ******************************************/
