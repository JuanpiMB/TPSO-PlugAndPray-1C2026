#include <headers/configuracion.h>

t_configuracion* configuracion = NULL;
t_log* logger_debug = NULL;

void leer_configuracion(char* path_config) {
    logger_debug = crear_logger_debug();
    t_config* config = config_create(path_config);
    if (config == NULL) {
        log_error(logger_debug, "No se pudo leer el archivo de configuracion en la ruta: %s", path_config);
        log_destroy(logger_debug);
        return;
    }
    if (chequear_configuracion(config, logger_debug) == false) {
        config_destroy(config);
        log_destroy(logger_debug);
        return;
    }
    configuracion = malloc(sizeof(t_configuracion));
    if (configuracion == NULL) {
        config_destroy(config);
        return;
    }

    configuracion->puerto_escucha = strdup(config_get_string_value(config, "PUERTO_ESCUCHA"));
    configuracion->ip_kernel_memory = strdup(config_get_string_value(config, "IP_KERNEL_MEMORY"));
    configuracion->puerto_kernel_memory = strdup(config_get_string_value(config, "PUERTO_KERNEL_MEMORY"));
    configuracion->log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    configuracion->memory_delay = config_get_int_value(config, "MEMORY_DELAY");


    if (chequear_validez_configuracion(logger_debug) == false) {
        free(configuracion->puerto_escucha);
        free(configuracion->puerto_kernel_memory);
        free(configuracion);
        configuracion = NULL;
        config_destroy(config);
        return;
    }

    config_destroy(config);
}

bool chequear_configuracion(t_config* config, t_log* logger_debug) {
    if (config_has_property(config, "PUERTO_ESCUCHA") == false) {
        log_error(logger_debug, "No se encontro la propiedad PUERTO_ESCUCHA en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "PUERTO_KERNEL_MEMORY") == false) {
        log_error(logger_debug, "No se encontro la propiedad PUERTO_KERNEL_MEMORY en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "LOG_LEVEL") == false) {
        log_error(logger_debug, "No se encontro la propiedad LOG_LEVEL en el archivo de configuracion");
        return false;
    }
    return true;
    if (config_has_property(config, "MEMORY_DELAY") == false) {
        log_error(logger_debug, "No se encontro la propiedad MEMORY_DELAY en el archivo de configuracion");
        return false;
    }
}

bool chequear_validez_configuracion(t_log* logger_debug) {
    if (configuracion->puerto_escucha == NULL || strlen(configuracion->puerto_escucha) == 0) {
        return false;
    }
    if (configuracion->puerto_kernel_memory == NULL || strlen(configuracion->puerto_kernel_memory) == 0) {
        return false;
    }
    if (configuracion->memory_delay < 0) {
        return false;
    }
    if (configuracion->log_level < LOG_LEVEL_TRACE || configuracion->log_level > LOG_LEVEL_ERROR) {
        return false;
    }
    return true;
}

t_log* crear_logger_debug() {
    return log_create("storage_debug.log", "storage", true, log_level_from_string("INFO"));
}
