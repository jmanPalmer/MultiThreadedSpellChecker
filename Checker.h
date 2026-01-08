#ifndef CHECKER

double getCosine(int*v1, int*v2); //function to get the cosine similarity
void fillVec(int*vec, char*word);//this will fill up the vector with the respective frequencies
void* workLoop(void*arg); //pass through the thread number or possibly a file pointer location thing? (Still working out how I want to handle this)

typedef struct{

    int threadNum; 
    char*word; //word
    char* topWord; //Word corresponding to the highest score
    double* highestScore; // have the threads all interact with one singular high score
    int* vecOne; 
    pthread_mutex_t* topLock; //pointer that points to the single lock so we can share it across threads

}thread_input;


#endif