#ifndef MBEDTLS_CONFIG_DOT15D4_H
#define MBEDTLS_CONFIG_DOT15D4_H

/* System support */
#define MBEDTLS_PLATFORM_C
#define MBEDTLS_PLATFORM_MEMORY

/* Only AES-CCM */
#define MBEDTLS_AES_C
#define MBEDTLS_CIPHER_C
#define MBEDTLS_CCM_C

#include "mbedtls/check_config.h"
#endif /* MBEDTLS_CONFIG_DOT15D4_H */