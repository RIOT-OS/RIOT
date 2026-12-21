/*
 * SPDX-FileCopyrightText: 2023 HAW Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     tests
 * @{
 *
 * @file
 * @brief       Test application for the PSA Crypto key encoding module
 *
 * @author      Lena Boeckmann <lena.boeckmann@haw-hamburg.de>
 *
 * @}
 */

#include "psa/crypto.h"
#include "tests_psa_persistent_storage.h"

void tests_psa_persistent_storage_cleanup(void)
{
    for (psa_key_id_t id = 1; id <= TEST_PSA_MAX_KEY_ID; id++) {
        psa_destroy_key(id);
    }
}

int main(void)
{
    /* Remove the keys left in storage by a previous run */
    tests_psa_persistent_storage_cleanup();

    TESTS_START();
    TESTS_RUN(tests_psa_persistent_single_key_storage());
    TESTS_RUN(tests_psa_persistent_asym_keypair_storage());
    TESTS_RUN(tests_psa_fail_overwrite_existing_key());
    TESTS_END();
    return 0;
}
