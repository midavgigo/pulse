/* lines.c ... */

/*
 * This example creates an SDL window and renderer, and then draws some lines
 * to it every frame.
 *
 * This code is public domain. Feel free to use it for any purpose!
 */

#define SDL_MAIN_USE_CALLBACKS 1  /* use the callbacks instead of main() */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <vector>
#include <cmath>
#include <unistd.h>
#include <iostream>
#include <mutex>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

/* We will use this renderer to draw into this window every frame. */
static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
std::vector<float> line;
std::mutex line_mutex;
pthread_t tid;
int sock;

void* accepter(void * args){
    sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in saddr = {
        AF_INET,
        htons(4561),
        INADDR_ANY
    };
    if(bind(sock, (sockaddr *)&saddr, sizeof(saddr)) >= 0){
        while(true){
            if(listen(sock, 1)==0){
                int client = accept(sock, NULL, NULL);
                float buf[100];
                recv(client, buf, 100*sizeof(float), 0);
                std::lock_guard<std::mutex> guard(line_mutex);
                for(int i = 0; i < 100; i++){
                    line[i] = buf[i];
                }
                close(client);
            }else{
                std::cout<<"Error listen\n";
            }
        }
    }else{
        std::cout<<"Error bind\n";
    }
    return NULL;
}

/* This function runs once at startup. */
SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
    SDL_SetAppMetadata("Example Renderer Lines", "1.0", "com.example.renderer-lines");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_CreateWindowAndRenderer("examples/renderer/lines", 640, 480, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_SetRenderLogicalPresentation(renderer, 640, 480, SDL_LOGICAL_PRESENTATION_LETTERBOX);

    line.resize(100);

    pthread_create(&tid,NULL,accepter,NULL);

    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs when a new event (mouse input, keypresses, etc) occurs. */
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;  /* end the program, reporting success to the OS. */
    }
    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once per frame, and is the heart of the program. */
SDL_AppResult SDL_AppIterate(void *appstate)
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    std::lock_guard<std::mutex> guard(line_mutex);
    for(int i = 0; i < 99; i++){
        SDL_RenderLine(renderer, i*6, -line[i]+240, (i+1)*6, -line[i+1]+240);
    }

    SDL_RenderPresent(renderer);  /* put it all on the screen! */
    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once at shutdown. */
void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    pthread_detach(tid);
    close(sock);
    /* SDL will clean up the window/renderer for us. */
}