#ifndef HEADERS_CONFIGURACION_H_
#define HEADERS_CONFIGURACION_H_

#include <headers/estructuras.h>

// Funciones de configuración

/**
 * @brief Lee y carga la configuración del proceso storage desde un archivo.
 * @param path_config Ruta al archivo de configuración.
 * @return Puntero a la estructura de configuración cargada o NULL en caso de error.
 */
void leer_configuracion(char* path_config);

/**
 * @brief Verifica que todas las propiedades requeridas estén presentes en el archivo de configuración.
 * @param config Estructura de configuración de commons a verificar.
 * @param logger_debug Logger para registrar errores.
 * @return true si todas las propiedades están presentes, false en caso contrario.
 */
bool chequear_configuracion(t_config* config, t_log* logger_debug);

/**
 * @brief Valida que los valores de configuración cargados sean válidos.
 * @param configuracion Estructura de configuración a validar.
 * @param logger_debug Logger para registrar errores.
 * @return true si la configuración es válida, false en caso contrario.
 */
bool chequear_validez_configuracion(t_log* logger_debug);

/**
 * @brief Crea un logger para mensajes de depuración.
 * @return Puntero al logger creado.
 */
t_log* crear_logger_debug();

void enumerate_allocation_strategies(t_config* config);

#endif /* HEADERS_CONFIGURACION_H_ */
