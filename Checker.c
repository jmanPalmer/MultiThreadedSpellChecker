#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <math.h>
#include <ctype.h>
#include "Checker.h"

#define NumOfThreads 10 //change to whatever you want, check in console for the number of threads available though
#define NumOfWords 370105 //this is the number of words in our dictionary
#define ThreadStep NumOfWords/NumOfThreads//chunks of the dictionary, how many words each thread will cover, like a "step"

int main(){


    //define the needed variables
    pthread_t* threads = malloc(sizeof(pthread_t)*NumOfThreads);
    char* word = malloc(200); //word from the user
    double* highScore = malloc(sizeof(double));
    *highScore = 0;
    char* topWord = malloc(50);
    int vecOne [256] = {0};//vectorized word used for cosine similarity
    
    //initialize mutex
    pthread_mutex_t lock; //prevent race conditions when updating top matches
    pthread_mutex_init(&lock, NULL);
    
    //get the word from the user
    printf("Type your word:");
    scanf("%s", word);
    fillVec(vecOne,word);//vectorize the word input

    thread_input* tmpInput;
    //create the and activate the threads
    int threadCounter = 0;
    while(threadCounter<NumOfThreads){

        tmpInput = malloc(sizeof(thread_input));//create new instance of arg, each needs to have a unique thread number
        tmpInput->threadNum = threadCounter;//store the thread number
        tmpInput->word = word;
        tmpInput->vecOne = vecOne;
        tmpInput->topLock = &lock; //store address so all threads reference the same mutex
        tmpInput->topWord = topWord;
        tmpInput->highestScore = highScore;
        
        pthread_create(&threads[threadCounter],NULL,workLoop,tmpInput);
        threadCounter++;
    }

    //wait for all threads to finish
    for(int k=0; k<NumOfThreads; k++){
        pthread_join(threads[k], NULL);
    }

    //print out highest match
    printf("Closest word: %s\nWith a score of %lf", topWord, *highScore);

    //free up relevant memory and destroy mutexes
    free(threads);
    free(word);
    free(highScore);
    free(topWord);
    pthread_mutex_destroy(&lock);


    return 0;
}

void fillVec(int*vec, char*word){
    //in this function we already assume that the space in our integer array is already allocated
    for(int i = 0; i<strlen(word); i++){
        vec[tolower(word[i])]++;
    }
}

//we hardcode set the arrays to be initially arrays of size 256 filled with 0's
double getCosine(int*v1, int*v2){

    double dotProd = 0; //dot product between vectors
    double mag1 = 0; //magnitude of first vector
    double mag2 = 0; //magnitude of second vector
    double t1 = 0; //squared total of vector 1
    double t2 = 0; //squared total of vector 2

    //get dot product and magnitude
    for(int i = 0; i<256; i++){

        //get the dot product, the summation of all indexes values multiplied together
        dotProd += (double)v1[i]*(double)v2[i];

        //get the squared totals of all components
        t1+= (double)(v1[i])*v1[i];
        t2+= (double)(v2[i])*v2[i];

        //second vector is the one that is constantly changing with new words, save time by reinitializing to 0 whilst we loop through
        v2[i] = 0;
    }

    if(t1 == 0 || t2 == 0){
        return 0.0; //avoid divide by 0
    }

    return dotProd/(sqrt(t1)*sqrt(t2)); //return the cosne similarity

}

//search through an assigned chunk of the dictionairy and save the closest word and its score into memory
void* workLoop(void*arg){

    //what we'll use to read contents from the file
    thread_input* input = (thread_input*)arg; //typecast our argument
    char* buffer = malloc(50); //used to step through and temporarily store the word for analysis
    FILE* fp = fopen("words_alpha.txt","r"); //pointer to the file
    int linesToSkip = (input->threadNum)*ThreadStep;
    int tempVec[256] = {0};
    double tempScore = 0;

    //skip to the nth word for the thread
    for(int i = 0; i<linesToSkip; i++){
        if(fgets(buffer,50, fp)==NULL){ //read in the words to move the file pointer, if NULL reached EOF break
            break;
        }
    }

    //cover the chunk of words
    for(int j = 0; j<=ThreadStep; j++){

        //read in, vectorize and generate score
        if(fgets(buffer,50, fp)!=NULL){
            buffer[strcspn(buffer, "\r\n")] = '\0'; //strip buffer of newline and /r (I downloaded the file off windows)
            fillVec(tempVec,buffer);//vectorize the word, updates our tempVec
            tempScore = getCosine(input->vecOne, tempVec); //get the cosine similarity

            //interacting with shared memory, get lock and check
            pthread_mutex_lock(input->topLock);
            if(tempScore>=*(input->highestScore)){//if higher or the same, want to check if this is the original word and then check if its more similar than what we already have
                
                //if its a perfect match set the score to 1 (perfect) and break
                if(strcmp(input->word,buffer)==0){
                    *(input->highestScore) = 5.0; //make it impossibly high since this is literally just the word
                    strcpy(input->topWord, buffer);
                    pthread_mutex_unlock(input->topLock); //release lock before breaking out of loop
                    break;
                }
                if(tempScore>*(input->highestScore)){ //only want to change if its score was higher
                    *(input->highestScore) = tempScore;
                    strcpy(input->topWord, buffer);
                }
            }
            pthread_mutex_unlock(input->topLock); //release lock after checking
        }
        else{ //reached EOF
            break;
        }
    }

    //frees/close
    free(buffer);
    fclose(fp);
    free(input);//no longer need input so we free it
    return NULL;
}
