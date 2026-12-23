#ifndef CATALOG_H_
#define CATALOG_H_

#include "library/library.h"

enum catalog_res {
    CATALOG_READ_OK,
    CATALOG_READ_EMPTY,
    CATALOG_READ_MALFORMED,
    CATALOG_INVALID,
    CATALOG_READ_FAIL,
};

enum catalog_res parse_catalog(const char *buffer, unsigned int buffer_len, struct lib_book_catalog *catalog);

#endif