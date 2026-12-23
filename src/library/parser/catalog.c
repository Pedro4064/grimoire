#include <stdbool.h>
#include <string.h>
#include "library/parser/catalog.h"
#include "library/library.h"

#define NEW_LINE '\n'
#define DELIMITER '\t'
#define ENTRY_NUM_COL 3

#define MAX(a,b) ((a>b) ? a:b)
#define MIN(a,b) ((a>b) ? b:a)

enum parse_field_result {
    PARSE_OK = 0,
    PARSE_FAIL
};

static int parser_math_pow(int num, unsigned int expo)
{
    int res = 1;
    for (int i = 0; i < expo; i++)
        res *= num;

    return res;
}

static enum parse_field_result parse_check_numeric_field(const char *buffer, unsigned int buffer_len, int col_start_idx, int col_end_idx)
{
    for (int char_idx = col_start_idx; char_idx <= col_end_idx && char_idx < buffer_len && char_idx >= 0; char_idx++) {
        if (buffer[char_idx] > '9' || buffer[char_idx] < '0')
            return PARSE_FAIL;
    }

    return PARSE_OK;
}

static int parse_numeric_field(const char *buffer, unsigned int buffer_len, int col_start_idx, int col_end_idx)
{
    int res = 0;
    int num_digit = 0;
    int order_magnitude = col_end_idx - col_start_idx;

    for (int digit_idx = 0; digit_idx <= order_magnitude && col_start_idx+digit_idx <= col_end_idx ; digit_idx++) {
        num_digit = buffer[col_start_idx + digit_idx] - '0';
        res += parser_math_pow(10, order_magnitude - digit_idx)*num_digit;
    }

    return res;
}

static enum parse_field_result parse_title(const char *buffer, unsigned int buffer_len, int col_start_idx, int col_end_idx, struct lib_book_entry *entry)
{

    int title_len = MAX(col_end_idx - col_start_idx + 1, 0);
    memcpy(entry->name, &buffer[col_start_idx], MIN(title_len, LIB_MAX_BOOK_NAME_LEN_));
    return PARSE_OK;
}

static enum parse_field_result parse_read(const char *buffer, unsigned int buffer_len, int col_start_idx, int col_end_idx, struct lib_book_entry *entry)
{
    enum parse_field_result res = PARSE_OK;
    res = parse_check_numeric_field(buffer, buffer_len, col_start_idx, col_end_idx);
    if (res != PARSE_OK)
        return res;

    entry->read = (unsigned int)parse_numeric_field(buffer, buffer_len, col_start_idx, col_end_idx);

    return PARSE_OK;
}

static enum parse_field_result parse_total(const char *buffer, unsigned int buffer_len, int col_start_idx, int col_end_idx, struct lib_book_entry *entry)
{
    enum parse_field_result res = PARSE_OK;
    res = parse_check_numeric_field(buffer, buffer_len, col_start_idx, col_end_idx);
    if (res != PARSE_OK)
        return res;

    entry->total = (unsigned int)parse_numeric_field(buffer, buffer_len, col_start_idx, col_end_idx);

    return PARSE_OK;
}

static enum parse_field_result parse_fields(int col_idx, const char *buffer, unsigned int buffer_len, int col_start_idx, int col_end_idx, struct lib_book_entry *entry)
{
    enum parse_field_result parse = PARSE_OK;
    switch (col_idx) {
        case 0:
            parse = parse_title(buffer, buffer_len, col_start_idx, col_end_idx, entry);
            break;
        case 1:
            parse = parse_read(buffer, buffer_len, col_start_idx, col_end_idx, entry);
            break;
        case 2:
            parse = parse_total(buffer, buffer_len, col_start_idx, col_end_idx, entry);
            break;
        default:
            break;
    }

    return parse;
}

enum catalog_res parse_catalog(const char *buffer, unsigned int buffer_len, struct lib_book_catalog *catalog)
{
    enum parse_field_result parse = PARSE_OK;
    int entry_buffer_start_idx = 0;
    int entry_idx = 0;
    char col_idx  = 0; 

    if (NULL == buffer)
        return CATALOG_READ_FAIL;
    else if (NULL == catalog)
        return CATALOG_INVALID;

    struct lib_book_entry *entries = catalog->book_entries;
    for (int char_idx = 0; char_idx < buffer_len && entry_idx < catalog->max_num_entries; char_idx++) {

        bool last_field = (ENTRY_NUM_COL == col_idx+1 && (NEW_LINE == buffer[char_idx] || '\0' == buffer[char_idx]));
        bool field_del_found = (DELIMITER == buffer[char_idx]);
        if((field_del_found ||  last_field)){

            parse = parse || parse_fields(col_idx, buffer, buffer_len, entry_buffer_start_idx, char_idx-1, &entries[entry_idx]);
            entry_buffer_start_idx = char_idx+1;
            col_idx++;
        }
        

        if(NEW_LINE == buffer[char_idx] || '\0' == buffer[char_idx]){
            // Does not store malformed entries, override
            int last_entry_last_col_idx = col_idx;
            col_idx = 0;
            if(ENTRY_NUM_COL != last_entry_last_col_idx){
                entry_buffer_start_idx = char_idx+1;
                continue;
            }
            else if(PARSE_OK != parse){
                continue;
            }

            // If formatted ok and all fields populated, ok
            entry_idx++;
            catalog->num_books++;
        }
    }

    if (PARSE_OK == parse)
        return CATALOG_READ_FAIL;
    else if(0 == entry_idx)
        return CATALOG_READ_EMPTY;
    else
        return CATALOG_READ_OK;
}