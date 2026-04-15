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
        log_error(logger_debug, "Error al asignar memoria para la configuracion");
        config_destroy(config);
        return;
    }

    configuracion->log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    configuracion->puerto_kernel_memory = strdup(config_get_string_value(config, "PUERTO_KERNEL_MEMORY"));
    configuracion->ip_kernel_memory = strdup(config_get_string_value(config, "IP_KERNEL_MEMORY"));
    configuracion->puerto_kernel_scheduler = strdup(config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER"));
    configuracion->ip_kernel_scheduler = strdup(config_get_string_value(config, "IP_KERNEL_SCHEDULER"));
    configuracion->puerto_memory_stick = strdup(config_get_string_value(config, "PUERTO_MEMORY_STICK"));
    configuracion->ip_memory_stick = strdup(config_get_string_value(config, "IP_MEMORY_STICK"));

    if (chequear_validez_configuracion(logger_debug) == false) {
        free(configuracion->puerto_kernel_memory);
        free(configuracion->ip_kernel_memory);
        free(configuracion->puerto_kernel_scheduler);
        free(configuracion->ip_kernel_scheduler);
        free(configuracion->puerto_memory_stick);
        free(configuracion->ip_memory_stick);
        free(configuracion);
        configuracion = NULL;
        config_destroy(config);
        return;
    }

    config_destroy(config);
}

bool chequear_configuracion(t_config* config, t_log* logger_debug) {
    if (config_has_property(config, "PUERTO_KERNEL_MEMORY") == false) {
        log_error(logger_debug, "No se encontro la propiedad PUERTO_KERNEL_MEMORY en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "IP_KERNEL_MEMORY") == false) {
        log_error(logger_debug, "No se encontro la propiedad IP_KERNEL_MEMORY en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "IP_KERNEL_SCHEDULER") == false) {
        log_error(logger_debug, "No se encontro la propiedad IP_KERNEL_SCHEDULER en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "PUERTO_MEMORY_STICK") == false) {
        log_error(logger_debug, "No se encontro la propiedad PUERTO_MEMORY_STICK en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "IP_MEMORY_STICK") == false) {
        log_error(logger_debug, "No se encontro la propiedad IP_MEMORY_STICK en el archivo de configuracion");
        return false;
    }
    return true;
}

bool chequear_validez_configuracion(t_log* logger_debug) {
    if (configuracion->puerto_kernel_memory == NULL || strlen(configuracion->puerto_kernel_memory) == 0) {
        log_error(logger_debug, "PUERTO_KERNEL_MEMORY invalido");
        return false;
    }
    if (configuracion->log_level < LOG_LEVEL_TRACE || configuracion->log_level > LOG_LEVEL_ERROR) {
        log_error(logger_debug, "LOG_LEVEL invalido");
        return false;
    }
    if (configuracion->ip_kernel_memory == NULL || strlen(configuracion->ip_kernel_memory) == 0) {
        log_error(logger_debug, "IP_KERNEL_MEMORY invalida");
        return false;
    }
    if (configuracion->puerto_kernel_scheduler == NULL || strlen(configuracion->puerto_kernel_scheduler) == 0) {
        log_error(logger_debug, "PUERTO_KERNEL_SCHEDULER invalido");
        return false;
    }
    if (configuracion->ip_kernel_scheduler == NULL || strlen(configuracion->ip_kernel_scheduler) == 0) {
        log_error(logger_debug, "IP_KERNEL_SCHEDULER invalida");
        return false;
    }
    if (configuracion->puerto_memory_stick == NULL || strlen(configuracion->puerto_memory_stick) == 0) {
        log_error(logger_debug, "PUERTO_MEMORY_STICK invalido");
        return false;
    }
    if (configuracion->ip_memory_stick == NULL || strlen(configuracion->ip_memory_stick) == 0) {
        log_error(logger_debug, "IP_MEMORY_STICK invalida");
        return false;
    }
    return true;
}

t_log* crear_logger_debug() {
    return log_create("cpu_debug.log", "cpu", true, log_level_from_string("INFO"));
}

void destruir_config() {
    if (configuracion == NULL) return;
    free(configuracion->puerto_kernel_memory);
    free(configuracion->ip_kernel_memory);
    free(configuracion->puerto_kernel_scheduler);
    free(configuracion->ip_kernel_scheduler);
    free(configuracion->puerto_memory_stick);
    free(configuracion->ip_memory_stick);

    free(configuracion);
    configuracion = NULL;
}