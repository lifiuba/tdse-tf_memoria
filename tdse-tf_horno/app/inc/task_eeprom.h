/*
 * task_eeprom.h
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 */

#ifndef TASK_EEPROM_H_
#define TASK_EEPROM_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** external functions declaration ***********************/
extern void task_eeprom_init(void *parameters);
extern void task_eeprom_update(void *parameters);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_EEPROM_H_ */

/********************** end of file ******************************************/
