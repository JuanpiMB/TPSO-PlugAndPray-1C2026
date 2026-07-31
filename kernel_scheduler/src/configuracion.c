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
    configuracion->planification_algorithm = strdup(config_get_string_value(config, "PLANIFICATION_ALGORITHM"));
    configuracion->rr_quantum = config_get_int_value(config, "RR_QUANTUM");
    configuracion->queue_preemption = config_get_int_value(config, "QUEUE_PREEMPTION");
    configuracion->log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    configuracion->suspension_timeout = config_get_int_value(config, "SUSPENSION_TIMEOUT");
    char** array_queues_algorithms = config_get_array_value(config, "QUEUES_ALGORITHMS");
    configuracion->queues_algorithms = list_create();
    for (int i = 0; array_queues_algorithms[i] != NULL; i++) {
        list_add(configuracion->queues_algorithms, strdup(array_queues_algorithms[i]));
    }


    if (chequear_validez_configuracion(logger_debug) == false) {
        free(configuracion->puerto_escucha);
        free(configuracion->puerto_kernel_memory);
        free(configuracion->planification_algorithm);
        list_destroy(configuracion->queues_algorithms);
        free(configuracion);
        configuracion = NULL;
        config_destroy(config);
        return;
    }

    string_array_destroy(array_queues_algorithms);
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
    if (config_has_property(config, "PLANIFICATION_ALGORITHM") == false) {
        log_error(logger_debug, "No se encontro la propiedad PLANIFICATION_ALGORITHM en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "RR_QUANTUM") == false) {
        log_error(logger_debug, "No se encontro la propiedad RR_QUANTUM en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "QUEUE_PREEMPTION") == false) {
        log_error(logger_debug, "No se encontro la propiedad QUEUE_PREEMPTION en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "LOG_LEVEL") == false) {
        log_error(logger_debug, "No se encontro la propiedad LOG_LEVEL en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "SUSPENSION_TIMEOUT") == false) {
        log_error(logger_debug, "No se encontro la propiedad SUSPENSION_TIMEOUT en el archivo de configuracion");
        return false;
    return true;
}

bool chequear_validez_configuracion(t_log* logger_debug) {
    if (configuracion->puerto_escucha == NULL || strlen(configuracion->puerto_escucha) == 0) {
        return false;
    }
    if (configuracion->puerto_kernel_memory == NULL || strlen(configuracion->puerto_kernel_memory) == 0) {
        return false;
    }
    if (configuracion->planification_algorithm == NULL || strlen(configuracion->planification_algorithm) == 0) {
        return false;
    }
    if (configuracion->rr_quantum < 0) {
        return false;
    }
    if (configuracion->log_level < LOG_LEVEL_TRACE || configuracion->log_level > LOG_LEVEL_ERROR) {
        return false;
    }
    if (configuracion->suspension_timeout < 0) {
        return false;
    }
    return true;
}

t_log* crear_logger_debug() {
    return log_create("storage_debug.log", "storage", true, log_level_from_string("INFO"));
}
