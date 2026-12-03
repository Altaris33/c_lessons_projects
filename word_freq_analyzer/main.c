#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>

#define MAX_WORD_LENGTH 32
#define MAX_UNIQUE_WORDS 500

/**
 * REQUIREMENTS:
 * - read the input stream from the stdin or a file 
 * - 
 * 
 * Write the following to standard output:
 *  - A header: word, one tab, count.
 *  - One line per distinct word, sorted ascending by normalized ASCII spelling. Each line contains the word, one tab, and its decimal count.
 *  - One blank line.
 *  - total_words, one tab, and the total number of recognized word occurrences.
 *  - unique_words, one tab, and the number of entries.
 * 
 * For input The cat and the cat., the output is:
 *
 *   word	count
 *   and	1
 *   cat	2
 *   the	2

 *   total_words	5
 *   unique_words	3
 * 
 * USAGES:
 *   ./wordfreq sample.txt
 *   ./wordfreq < sample.txt
 *   printf 'The cat and the cat.\n' | ./wordfreq
 *   ./wordfred --help
 * 
 * --help prints a short usage description to standard output without analyzing input.
 */

typedef struct Word
{
    char content[MAX_WORD_LENGTH - 1];
    size_t count;
} Word;

typedef struct WordIndex {
    struct Word entries[MAX_UNIQUE_WORDS];
    size_t used;
    size_t total_words;
} WordIndex;


void to_lowercase(char *s) {
    while (*s != '\0')
    {
        if (*s >= 'a' && *s <= 'z')
        {
            *s = *s + ('a' - 'A');  
        }
         ++s;
    }
}

void print_header() {
    printf("Word\t\tCount\n");
}

char *read_sentence()
{
    size_t capacity = 16;
    size_t len = 0;
    char *text = malloc(capacity);

    if(text == NULL)
    {
        return NULL;
    }

    printf("Enter the words to be scanned: ");

    int ch;

    while((ch = getchar()) != '\n' && ch != EOF)
    {
        if (len + 1 >= capacity)
        {
            size_t new_capacity = capacity * 2;
            char *temp = realloc(text, new_capacity);
            if (temp == NULL)
            {
                free(text);
                printf("read_sentence(): Failed to resize the buffer.\n");
                return NULL;
            }
            text = temp;
            capacity = new_capacity;
        }
        text[len] = (char) ch;
        len++;
    }
    text[len] = '\0';
    return text;
}


int main(){

    printf("Word Frequency Analyzer: ON\n");
    printf("-----------------------------\n");

    // 39 bytes + the NULL character
    /*char input[40];
    printf("Please enter text to analyze: ");

    if (fgets(input, sizeof input, stdin) == NULL)
    {
        printf("Something went wrong with input.\n");
        return -1;
    }
    printf("%s\n", input);

    // Iterate over the string
    for (size_t i = 0; i < strlen(input); i++)
    {
        printf("%c ", input[i]);
    }
    */

//  i          -> walks through the entire sentence
//  word_start -> remembers the start of a word
//  word_count -> selects which word you're storing
//  j          -> walks through characters while copying that word
    size_t word_count = 0;
    size_t word_start;
    char *words[40];
    char *sentence = read_sentence();
    if (sentence == NULL)
    {
        printf("Failed to read and allocate the words.\n");
        return 1;
    }
    
  
    size_t i = 0;

    /* allocate space for each word */
    for (int k = 0; k < 40; k++)
    {
        words[k] = malloc(50 * sizeof(char));
    }

    while (sentence[i] != '\0')
    {
        /* current character is a space */
        while (sentence[i] == ' ')
        {
            ++i;
        }
        word_start = i;
        
        /* current character belongs to a word, search for the end of it */
        while (sentence[i] != 0x20 && sentence[i] != '\0')
        {
            // TODO : to fix - causes seg fault
            /*if (sentence[i] == ',' || sentence[i] == '!' || sentence[i] == '.')
            {
                break;
            }*/
            ++i;
        }
        
        /* now copy from word_start up to i: len = i - word_start */
        for (size_t j = 0; j < i - word_start; j++)
        {
            words[word_count][j] = sentence[word_start + j];
        }

        /* add '\0'*/
        words[word_count][i - word_start] = '\0';

        /* increment word count */
        word_count++;
    }
 

    // traverse the array of words
    // compare each word 
    // when two words are equal : increment the counter for that word
    // unique word will have a counter = 1 by the end of the traversal
     /* Iterate through the words */
    /*for (int i = 0; i < word_count; i++)
    {
        
    }*/
    
    
    print_header();
    printf("-----------------------------\n");

    /* Iterate through the found words */
    for (int i = 0; i < word_count; i++)
    {
        printf("%s\n", words[i]);
    }

    printf("-----------------------------\n");
    printf("Total:\t\n");
    printf("Unique:\t\n");

    return 0;
}