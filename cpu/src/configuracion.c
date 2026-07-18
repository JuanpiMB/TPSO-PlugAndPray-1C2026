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
    leer_memory_sticks_de_config(config);

    if (chequear_validez_configuracion(logger_debug) == false) {
        free(configuracion->puerto_kernel_memory);
        free(configuracion->ip_kernel_memory);
        free(configuracion->puerto_kernel_scheduler);
        free(configuracion->ip_kernel_scheduler);
        list_destroy_and_destroy_elements(configuracion->ip_memory_sticks, free);
        list_destroy_and_destroy_elements(configuracion->puerto_memory_sticks, free);
        config_destroy(config);
        free(configuracion);
        configuracion = NULL;
        return;
    }

    config_destroy(config);
}

void leer_memory_sticks_de_config(t_config* config) {
    configuracion->ip_memory_sticks = list_create();
    configuracion->puerto_memory_sticks = list_create();

    int i = 1;
    while (true) {
        char* clave_ip = string_from_format("IP_MEMORY_STICK%d", i);
        char* clave_puerto = string_from_format("PUERTO_MEMORY_STICK%d", i);

        if (!config_has_property(config, clave_ip)) {
            free(clave_ip);
            free(clave_puerto);
            break;
        }

        char* ip = config_get_string_value(config, clave_ip);
        char* puerto = config_get_string_value(config, clave_puerto);

        list_add(configuracion->ip_memory_sticks, strdup(ip));
        list_add(configuracion->puerto_memory_sticks, strdup(puerto));

        free(clave_ip);
        free(clave_puerto);
        i++;
    }

    log_info(logger_debug, "Config: %d Memory Sticks configuradas", list_size(configuracion->ip_memory_sticks));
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
    if (config_has_property(config, "IP_MEMORY_STICK1") == false) {
        log_error(logger_debug, "No se encontro la propiedad IP_MEMORY_STICK1 en el archivo de configuracion (se requiere al menos 1 Memory Stick)");
        return false;
    }
    if (config_has_property(config, "PUERTO_MEMORY_STICK1") == false) {
        log_error(logger_debug, "No se encontro la propiedad PUERTO_MEMORY_STICK1 en el archivo de configuracion (se requiere al menos 1 Memory Stick)");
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
    if (configuracion->ip_memory_sticks == NULL || configuracion->puerto_memory_sticks == NULL) {
        log_error(logger_debug, "Listas de Memory Sticks no inicializadas");
        return false;
    }
    if (list_size(configuracion->ip_memory_sticks) != list_size(configuracion->puerto_memory_sticks)) {
        log_error(logger_debug, "Cantidad de IPs y puertos de Memory Stick no coincide");
        return false;
    }
    if (list_size(configuracion->ip_memory_sticks) == 0) {
        log_error(logger_debug, "Debe configurarse al menos 1 Memory Stick");
        return false;
    }
    for (int i = 0; i < list_size(configuracion->ip_memory_sticks); i++) {
        char* ip = list_get(configuracion->ip_memory_sticks, i);
        char* puerto = list_get(configuracion->puerto_memory_sticks, i);
        if (ip == NULL || strlen(ip) == 0 || puerto == NULL || strlen(puerto) == 0) {
            log_error(logger_debug, "IP o puerto de Memory Stick #%d invalido", i + 1);
            return false;
        }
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
    list_destroy_and_destroy_elements(configuracion->ip_memory_sticks, free);
    list_destroy_and_destroy_elements(configuracion->puerto_memory_sticks, free);

    free(configuracion);
    configuracion = NULL;
}