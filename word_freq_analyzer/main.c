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
    printf("%s\n", text);
    return text;
}


int main(){

    printf("Word Frequency Analyzer: ON\n");
    printf("-----------------------------\n");

    size_t word_count = 0;
    size_t word_start;
    size_t capacity = 16;
    char **words = malloc(capacity * sizeof (*words));

    if (words == NULL)
    {
        return 1;
    }
    
    char *sentence = read_sentence();
    if (sentence == NULL)
    {
        printf("Failed to read and allocate the words.\n");
        return 1;
    }
  
    size_t i = 0;

    while (sentence[i] != '\0')
    {
        while (sentence[i] == ' ')
        {
            printf("space found\n");
            ++i;
        }
        word_start = i;
        
        /* current character belongs to a word, search for the end of it */
        while (sentence[i] != 0x20 && sentence[i] != '\0')
        {
            printf("currently in word: at sentence[%zu]: %c\n", i, sentence[i]);
            ++i;
        }
        
        /* now copy from word_start up to i: len = i - word_start */
        char *word = malloc((i - word_start) + 1);
        if (word == NULL)
        {
            printf("Failed to create the current word.\n");
            return 1;
        }

        for (size_t j = 0; j < i - word_start; j++)
        {
            word[j] = sentence[word_start + j];
        }
        word[i - word_start] = '\0';

        // store the copied word into the global array of words
        // add the '\0' character
        words[word_count] = word;
        word_count++;
    }

    // traverse the array of words
    // compare each word 
    // when two words are equal : increment the counter for that word
    // unique word will have a counter = 1 by the end of the traversal
    
    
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