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

    configuracion->puerto_escucha_memoria_contextos_ejecucion = strdup(config_get_string_value(config, "PUERTO_ESCUCHA_MEMORIA_CONTEXTOS_EJECUCION"));
    configuracion->puerto_escucha_memoria_usuario = strdup(config_get_string_value(config, "PUERTO_ESCUCHA_MEMORIA_USUARIO"));
    configuracion->log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    configuracion->segment_max_size = config_get_int_value(config, "SEGMENT_MAX_SIZE");
    enumerate_allocation_strategies(config);
    configuracion->instruction_delay = config_get_int_value(config, "INSTRUCTION_DELAY");
    configuracion->compaction_delay = config_get_int_value(config, "COMPACTION_DELAY");
    configuracion->scripts_basepath = strdup(config_get_string_value(config, "SCRIPTS_BASEPATH"));


    if (chequear_validez_configuracion(logger_debug) == false) {
        free(configuracion->puerto_escucha_memoria_contextos_ejecucion);
        free(configuracion->puerto_escucha_memoria_usuario);
        free(configuracion->scripts_basepath);
        free(configuracion);
        configuracion = NULL;
        config_destroy(config);
        return;
    }

    config_destroy(config);
}

bool chequear_configuracion(t_config* config, t_log* logger_debug) {
    if (config_has_property(config, "PUERTO_ESCUCHA_MEMORIA_CONTEXTOS_EJECUCION") == false) {
        log_error(logger_debug, "No se encontro la propiedad PUERTO_ESCUCHA_MEMORIA_CONTEXTOS_EJECUCION en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "PUERTO_ESCUCHA_MEMORIA_USUARIO") == false) {
        log_error(logger_debug, "No se encontro la propiedad PUERTO_ESCUCHA_MEMORIA_USUARIO en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "LOG_LEVEL") == false) {
        log_error(logger_debug, "No se encontro la propiedad LOG_LEVEL en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "SEGMENT_MAX_SIZE") == false) {
        log_error(logger_debug, "No se encontro la propiedad SEGMENT_MAX_SIZE en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "ALLOCATION_STRATEGY") == false) {
        log_error(logger_debug, "No se encontro la propiedad ALLOCATION_STRATEGY en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "INSTRUCTION_DELAY") == false) {
        log_error(logger_debug, "No se encontro la propiedad INSTRUCTION_DELAY en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "COMPACTION_DELAY") == false) {
        log_error(logger_debug, "No se encontro la propiedad COMPACTION_DELAY en el archivo de configuracion");
        return false;
    }
    if (config_has_property(config, "SCRIPTS_BASEPATH") == false) {
        log_error(logger_debug, "No se encontro la propiedad SCRIPTS_BASEPATH en el archivo de configuracion");
        return false;  
    }
    return true;
}

bool chequear_validez_configuracion(t_log* logger_debug) {
    if (configuracion->puerto_escucha_memoria_contextos_ejecucion == NULL || strlen(configuracion->puerto_escucha_memoria_contextos_ejecucion) == 0) {
        return false;
    }
    if (configuracion->puerto_escucha_memoria_usuario == NULL || strlen(configuracion->puerto_escucha_memoria_usuario) == 0) {
        return false;
    }
    if (configuracion->log_level < LOG_LEVEL_TRACE || configuracion->log_level > LOG_LEVEL_ERROR) {
        return false;
    }
    if (configuracion->segment_max_size <= 0) {
        return false;
    }
    if (configuracion->allocation_strategy != BEST_FIT && configuracion->allocation_strategy != WORST_FIT) {
        return false;
    }
    if (configuracion->instruction_delay < 0) {
        return false;
    }
    if (configuracion->compaction_delay < 0) {
        return false;
    }
    return true;
}

t_log* crear_logger_debug() {
    return log_create("storage_debug.log", "storage", true, log_level_from_string("INFO"));
}

void enumerate_allocation_strategies(t_config* config) {
    char*strategy_str = config_get_string_value(config, "ALLOCATION_STRATEGY");
    if (strcmp(strategy_str, "BEST") == 0) {
        configuracion->allocation_strategy = BEST_FIT;
    } else if (strcmp(strategy_str, "WORST") == 0) {
        configuracion->allocation_strategy = WORST_FIT;
    } else {
        log_error(logger_debug, "Estrategia de asignación desconocida: %s", strategy_str);
        configuracion->allocation_strategy = -1;
    }
}