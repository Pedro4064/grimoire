#ifndef LIBRARY_H_
#define LIBRARY_H_

#define LIB_MAX_BOOK_NAME_LEN_ 50
#define LIB_MAX_FLASH_CARD_LEN_ 50

struct lib_book_entry {
    char name[LIB_MAX_BOOK_NAME_LEN_];
    unsigned int read;
    unsigned int total;
};

struct lib_book_catalog {

    struct lib_book_entry* book_entries;
    unsigned int num_books;
    unsigned int max_num_entries;
};

struct lib_flash_card_entry {
    char question[LIB_MAX_FLASH_CARD_LEN_];
    char answer[LIB_MAX_FLASH_CARD_LEN_];
};

#endif