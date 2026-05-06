#include <nds.h>
#include <dswifi9.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <nds/ndstypes.h>
#include <nds/arm9/background.h>
#include <time.h>

#include <stdio.h>
#include <string.h>

#include <font8x8.h>
#include <blocks-tile.h>
#include <icons.h>

#include "definitions.h"
#include "graphicEngine.h"

char titles[MAX_POSTS][64];
char authors[MAX_POSTS][64];

void mainMenu(touchPosition touch);
int totalChunks = 0;
char full_response[4096];
int totalPosts = 0;
int currentPage = 0; 
char postIds[MAX_POSTS][256];

u16* mapTop;
u16* mapBottom;

char header[1024];
int headerLen = 0;
int headerEnded = 0;

int selectedPost = -1;

void lid_event();

void selectorSubReddit(touchPosition touch);

void cleanEscapes(char* str) {
    char* src = str;
    char* dst = str;

    while (*src) {
        if (*src == '\\') {
            src++;

            if (*src == 'n') {
                *dst++ = '\n';
            } else if (*src == '"') {
                *dst++ = '"';
            } else if (*src == '\\') {
                *dst++ = '\\';
            } else if (*src == '/') {
                *dst++ = '/';
            } else {
                *dst++ = *src;
            }

            if (*src) src++;
        } else {
            *dst++ = *src++;
        }
    }

    *dst = '\0';
}

void parsePosts(const char* json) {
    char buffer[128];
    int bufIndex = 0;

    int fieldIndex = 0; // 0 = title, 1 = author, 2 = id :D

    while (*json && totalPosts < MAX_POSTS) {
        if (*json == '"') {
            json++;
            bufIndex = 0;

            while (*json) {
                if (*json == '"' && *(json - 1) != '\\') break;

                if (bufIndex < sizeof(buffer) - 1) {
                    buffer[bufIndex++] = *json;
                }
                json++;
            }

            buffer[bufIndex] = '\0';
            cleanEscapes(buffer);

            if (fieldIndex == 0) {
                strncpy(titles[totalPosts], buffer, sizeof(titles[totalPosts]) - 1);
                titles[totalPosts][sizeof(titles[totalPosts]) - 1] = '\0';
            }
            else if (fieldIndex == 1) {
                strncpy(authors[totalPosts], buffer, sizeof(authors[totalPosts]) - 1);
                authors[totalPosts][sizeof(authors[totalPosts]) - 1] = '\0';
            }
            else if (fieldIndex == 2) {
                strncpy(postIds[totalPosts], buffer, sizeof(postIds[totalPosts]) - 1);
                postIds[totalPosts][sizeof(postIds[totalPosts]) - 1] = '\0';

                totalPosts++; 
            }

            fieldIndex = (fieldIndex + 1) % 3;
        }

        json++;
    }
}

char postContent[50][400];

#define MAX_CONTENT 256

char posts[MAX_POSTS][MAX_CONTENT];

void parseFullPost(const char* json) {
    totalChunks = 0;

    char buffer[512];
    int bufIndex = 0;

    int insideArray = 0;

    while (*json && totalChunks < MAX_CHUNKS) {

        if (*json == '[') {
            insideArray++;
        }

        if (*json == ']') {
            insideArray--;
        }

        if (*json == '"') {
            json++;
            bufIndex = 0;

            while (*json) {
                if (*json == '"' && *(json - 1) != '\\') break;

                if (bufIndex < sizeof(buffer) - 1) {
                    buffer[bufIndex++] = *json;
                }
                json++;
            }

            buffer[bufIndex] = '\0';
            cleanEscapes(buffer);

            if (insideArray >= 0) {
                strncpy(postContent[totalChunks], buffer, MAX_CONTENT - 1);
                postContent[totalChunks][MAX_CONTENT - 1] = '\0';
                totalChunks++;
            }
        }

        json++;
    }
}

void getPostFull(char* url, char* postId) {
    memset(postContent, 0, sizeof(postContent));
    drawText(mapTop, 2, 2, "Loading...", 0);

    char request_text[512];

    snprintf(request_text, sizeof(request_text),
        "GET /reddit-ds/fullpost.php?sub=%s HTTP/1.1\r\n"
        "Host: 192.168.0.237\r\n"
        "User-Agent: Nintendo DS\r\n\r\n",
        postId
    );

    struct hostent * myhost = gethostbyname(url);

    int my_socket = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in sain;
    sain.sin_family = AF_INET;
    sain.sin_port = htons(80);
    sain.sin_addr.s_addr = *((unsigned long *)(myhost->h_addr_list[0]));

    connect(my_socket, (struct sockaddr *)&sain, sizeof(sain));

    send(my_socket, request_text, strlen(request_text), 0);

    int recvd_len;
    int total_len = 0;

    while ((recvd_len = recv(my_socket, full_response + total_len, 255, 0)) > 0) {
        total_len += recvd_len;
    }

    full_response[total_len] = '\0';

    shutdown(my_socket, 0);
    closesocket(my_socket);
}

void getHttp(char* url, char* subReddit) {
//Função pega do exemplo de httpget do https://github.com/devkitPro/nds-examples/tree/master :D
    // Let's send a simple HTTP request to a server and print the results!
    drawIcon16(mapTop, 28, 20, ICON_LOADING, 2);
    // store the HTTP request for later
    char request_text[512];

    snprintf(request_text, sizeof(request_text),
        "GET /reddit-ds/tinypreview.php?sub=%s HTTP/1.1\r\n"
        "Host: 192.168.0.237\r\n"
        "User-Agent: Nintendo DS\r\n\r\n",
        subReddit
    );

    // Find the IP address of the server, with gethostbyname
    struct hostent * myhost = gethostbyname( url );
 

    // Create a TCP socket
    int my_socket;
    my_socket = socket( AF_INET, SOCK_STREAM, 0 );

    // Tell the socket to connect to the IP address we found, on port 80 (HTTP)
    struct sockaddr_in sain;
    sain.sin_family = AF_INET;
    sain.sin_port = htons(80);
    sain.sin_addr.s_addr= *( (unsigned long *)(myhost->h_addr_list[0]) );
    connect( my_socket,(struct sockaddr *)&sain, sizeof(sain) );
    
    // send our request
    send( my_socket, request_text, strlen(request_text), 0 );
    
    int recvd_len;
    char incoming_buffer[256];
    int header_passed = 0;

    int total_len = 0;

    while ((recvd_len = recv(my_socket, incoming_buffer, 255, 0)) > 0) {
        if (total_len + recvd_len < sizeof(full_response)) {
            memcpy(full_response + total_len, incoming_buffer, recvd_len);
            total_len += recvd_len;
        }
    }

    full_response[total_len] = '\0';

	shutdown(my_socket,0); // good practice to shutdown the socket.

	closesocket(my_socket); // remove the socket.
    drawText(mapTop, 2, 6, "Showing posts\n\n", 0);
    drawIcon16(mapTop, 28, 20, NULL_SPACE, 2);
    drawText(mapTop, 2, 8, "Click in one to read full\n\n", 0);
}

void showPostReddit(touchPosition touch){
    clearTextLayer(mapTop);
    clearTextLayer(mapBottom);

    drawWindow(mapTop, 1, 1, 30, 22, 1);

    getPostFull("192.168.0.237", postIds[selectedPost]);
    parseFullPost(full_response);
    drawText(mapTop, 2, 2, "Error!    ", 0);

    int currentPostChunck = 0;
    
    while(pmMainLoop()) {
        swiWaitForVBlank();
        scanKeys();
        touchRead(&touch);
        drawTextWrap(mapTop, 2, 2, 28, postContent[currentPostChunck], 0);
        drawTextWrap(mapBottom, 2, 2, 28, "HELP: First page is the title, the next ones is the post content. Press 'B' to return to SubReddit selector", 0);

        drawWindow(mapBottom, 1, 10, 28, 3, 1);
        drawText(mapBottom, 2, 11, "See Comments", 0);

        drawIcon16(mapBottom, 30, 0, ICON_UP, 2);
        drawIcon16(mapBottom, 30, 22, ICON_DOWN, 2);
        int keys = keysDown();
        if (keys & KEY_TOUCH) {

            int x = touch.px / 8; 
            int y = touch.py / 8;

            if (x >= 30 && x <= 32 && y >= 0 && y <= 2) {
                if (currentPostChunck > 0) {
                    currentPostChunck--;
                    clearTextLayer(mapTop);
                    clearTextLayer(mapBottom);

                    drawWindow(mapTop, 1, 1, 30, 22, 1);
                    drawIcon16(mapBottom, 30, 0, ICON_UP, 2);
                    drawIcon16(mapBottom, 30, 22, ICON_DOWN, 2);
                }
            }

            if (x >= 30 && y >= 22) {
                if (currentPostChunck < totalChunks - 1) {
                    currentPostChunck++;
                    clearTextLayer(mapTop);
                    clearTextLayer(mapBottom);

                    drawWindow(mapTop, 1, 1, 30, 22, 1);
                    drawIcon16(mapBottom, 30, 0, ICON_UP, 2);
                    drawIcon16(mapBottom, 30, 22, ICON_DOWN, 2);
                }
            }
        }

        if(keys & KEY_START) break;

        if(keys & KEY_B){
            selectorSubReddit(touch);
        }
    }
}

void showSubReddit(touchPosition touch, char* subReddit){
    clearTextLayer(mapTop);
    clearTextLayer(mapBottom);

    drawWindow(mapTop, 1, 1, 30, 22, 1);
    drawText(mapTop, 2, 2, "Connection to WI-FI\n\n", 0);
    drawText(mapTop, 2, 4, "r/\n\n", 0);
    drawText(mapTop, 4, 4, subReddit, 0);
    drawText(mapTop, 2, 6, "Loading...\n\n", 0);
    drawText(mapTop, 2, 6, "Press B to go back.\n\n", 0);
    if(!Wifi_InitDefault(WFC_CONNECT)) {
		drawText(mapTop, 2, 2, "Failed to connect! Check if DS is connected in WI-FI. Use a DSI for better resuts", 0);
        drawIcon16(mapTop, 28, 20, ICON_WIFIOFF, 4);
	} else {
		drawText(mapTop, 2, 2, "WI-FI is OK        \n\n", 0);
        drawIcon16(mapTop, 28, 20, ICON_WIFION, 4);
		getHttp("192.168.0.237", subReddit);
    }
    memset(titles, 0, sizeof(titles));
    memset(authors, 0, sizeof(authors));
    totalPosts = 0;
    parsePosts(full_response);
    animatePageSlide(mapBottom);
    
	while(pmMainLoop()) {
        swiWaitForVBlank();
        scanKeys();
        touchRead(&touch);
        int keys = keysDown();
        if (keys & KEY_TOUCH) {

            int x = touch.px / 8; // converte pixel → tile (8x8)
            int y = touch.py / 8;

            // botão BACK (esquerda)
            if (x >= 0 && x <= 2 && y >= 22) {
                if (currentPage > 0) {
                    currentPage--;
                    animatePageSlide(mapBottom);
                }
            }

            // botão NEXT (direita)
            if (x >= 30 && y >= 22) {
                if ((currentPage + 1) * 3 < totalPosts) {
                    currentPage++;
                    animatePageSlide(mapBottom);
                }
            }

            int start = currentPage * 3;

            if (y >= 2 && y <= 6){
                selectedPost = start + 0; 
                showPostReddit(touch);
            } 
            if (y >= 8 && y <= 12){
                selectedPost = start + 1;
                showPostReddit(touch);
            }
            if (y >= 14 && y <= 18){
                selectedPost = start + 2;
                showPostReddit(touch);
            }
        }

        if(keys & KEY_START) break;

        if(keys & KEY_B){
            selectorSubReddit(touch);
        }

                time_t raw;
        time(&raw);

        struct tm *t = localtime(&raw);

        char bufferTime[32];
        sprintf(bufferTime, "%02d:%02d:%02d",
            t->tm_hour,
            t->tm_min,
            t->tm_sec
        );

        drawText(mapBottom, 12, 20, bufferTime, 0);
    }
}

void selectorSubReddit(touchPosition touch){
    delayFrames(10);
    int page = 1;
    clearTextLayer(mapTop);
    clearTextLayer(mapBottom);
    drawWindow(mapTop, 1, 1, 30, 22, 1);
    
    while(pmMainLoop()){
        swiWaitForVBlank();
        scanKeys();
        touchRead(&touch);

        int x = touch.px / 8; 
        int y = touch.py / 8;
        drawText(mapBottom, 1, 1, "Pages that may work on DS:" , 0);

        drawIcon16(mapBottom, 30, 3, ICON_UP, 2);
        drawIcon16(mapBottom, 30, 22, ICON_DOWN, 2);
        
        int keys = keysDown();

        if ((keys & KEY_TOUCH) && x >= 30 && x <= 32 && y >= 3 && y <= 6 && page != 1) {
            page--;
            clearTextLayer(mapBottom);
        }
        
        if ((keys & KEY_TOUCH) && x >= 30 && x <= 32 && y >= 20 && y <= 23 && page != 2) {
            page++;
            clearTextLayer(mapBottom);
        }
        
        
        if(page == 1){

            drawWindow(mapBottom, 1, 3, 28, 3, 1);
            drawText(mapBottom, 2, 4, "r/AskReddit" , 0);
    
            if (x >= 1 && x <= 28 && y >= 3 && y <= 6) {
                showSubReddit(touch, "AskReddit");
            }
    
            drawWindow(mapBottom, 1, 7, 28, 3, 1);
            drawText(mapBottom, 2, 8, "r/Glitch_in_the_matrix" , 0);
    
            if (x >= 1 && x <= 28 && y >= 7 && y <= 9) {
                showSubReddit(touch, "Glitch_in_the_matrix");
            }
    
            drawWindow(mapBottom, 1, 11, 28, 3, 1);
            drawText(mapBottom, 2, 12, "r/talesfromtechsupport" , 0);
            
            if (x >= 1 && x <= 28 && y >= 11 && y <= 13) {
                showSubReddit(touch, "talesfromtechsupport");
            }

            drawWindow(mapBottom, 1, 15, 28, 3, 1);
            drawText(mapBottom, 2, 16, "r/TheoryOfReddit" , 0);
            
            if (x >= 1 && x <= 28 && y >= 15 && y <= 17) {
                showSubReddit(touch, "TheoryOfReddit");
            }

            drawWindow(mapBottom, 1, 19, 28, 3, 1);
            drawText(mapBottom, 2, 20, "r/Paranormal" , 0);
            
            if (x >= 1 && x <= 28 && y >= 19 && y <= 21) {
                showSubReddit(touch, "Paranormal");
            }
        }

        else if(page == 2){

            drawWindow(mapBottom, 1, 3, 28, 3, 1);
            drawText(mapBottom, 2, 4, "r/shortstories" , 0);
    
            if (x >= 1 && x <= 28 && y >= 3 && y <= 6) {
                showSubReddit(touch, "shortstories");
            }
    
            drawWindow(mapBottom, 1, 7, 28, 3, 1);
            drawText(mapBottom, 2, 8, "r/nosleep" , 0);
    
            if (x >= 1 && x <= 28 && y >= 7 && y <= 9) {
                showSubReddit(touch, "nosleep");
            }
    
            drawWindow(mapBottom, 1, 11, 28, 3, 1);
            drawText(mapBottom, 2, 12, "r/AskScience" , 0);
            
            if (x >= 1 && x <= 28 && y >= 11 && y <= 13) {
                showSubReddit(touch, "AskScience");
            }

            drawWindow(mapBottom, 1, 15, 28, 3, 1);
            drawText(mapBottom, 2, 16, "r/AskHistorians" , 0);
            
            if (x >= 1 && x <= 28 && y >= 15 && y <= 17) {
                showSubReddit(touch, "AskHistorians");
            }

            /*drawWindow(mapBottom, 1, 19, 28, 3, 1);
            drawText(mapBottom, 2, 20, "r/Paranormal" , 0);
            
            if (x >= 1 && x <= 28 && y >= 19 && y <= 21) {
                showSubReddit(touch, "Paranormal");
            }*/
        }


        if(keys & KEY_B){
            mainMenu(touch);
        }

        time_t raw;
        time(&raw);

        struct tm *t = localtime(&raw);

        char bufferTime[32];
        sprintf(bufferTime, "Now Is: %02d:%02d:%02d",
            t->tm_hour,
            t->tm_min,
            t->tm_sec
        );

        drawText(mapTop, 2, 2, bufferTime, 0);
    }
}

#define IMG_W 128
#define IMG_H 128
#define IMG_SIZE (IMG_W * IMG_H * 2)

u16 imageBuffer[IMG_W * IMG_H];

void getImage(char* host, char* imageUrl) {

    char request[512];

    snprintf(request, sizeof(request),
        "GET /reddit-ds/image_processor.php?url=%s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Connection: close\r\n\r\n",
        imageUrl, host
    );

    struct hostent *myhost = gethostbyname(host);

    int sock = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in sain;
    sain.sin_family = AF_INET;
    sain.sin_port = htons(80);
    sain.sin_addr.s_addr = *((unsigned long*)myhost->h_addr_list[0]);

    connect(sock, (struct sockaddr*)&sain, sizeof(sain));

    send(sock, request, strlen(request), 0);

    // 🔥 ler resposta
    int received;
    char buffer[512];

    int headerEnded = 0;
    int imgIndex = 0;

    while ((received = recv(sock, buffer, sizeof(buffer), 0)) > 0) {

        for (int i = 0; i < received; i++) {

            if (!headerEnded) {
                if (headerLen < sizeof(header)-1) {
                    header[headerLen++] = buffer[i];
                    header[headerLen] = '\0';
                }

                if (strstr(header, "\r\n\r\n")) {
                    headerEnded = 1;
                    imgIndex = 0;
                }
            } else {
                if (imgIndex < IMG_SIZE) {
                    ((u8*)imageBuffer)[imgIndex++] = buffer[i];
                }
            }
        }
    }

    closesocket(sock);
}

void image_viewer(char* url){
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);

    int bg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);

    getImage("192.168.0.237", url);

    dmaCopy(imageBuffer, BG_GFX, IMG_W * IMG_H * 2);

    char debug[64];

sprintf(debug, "%02X %02X %02X %02X",
    ((u8*)imageBuffer)[0],
    ((u8*)imageBuffer)[1],
    ((u8*)imageBuffer)[2],
    ((u8*)imageBuffer)[3]
);

drawText(mapBottom, 2, 2, debug, 0);
}

void mainMenu(touchPosition touch){
    clearTextLayer(mapTop);
    clearTextLayer(mapBottom);

    drawRedditLogo64x64(mapTop, 12, 6);
    drawText(mapTop, 9, 0, "Reddit For DS", 0);
    drawText(mapTop, 8, 1, "Because why not?", 0);
    drawText(mapTop, 4, 22, "Horribly programmed by:", 0);
    drawText(mapTop, 6, 23, "@esqueleto_o_idiota", 0);
    while(pmMainLoop()){
        swiWaitForVBlank();
        scanKeys();
        touchRead(&touch);
        int x = touch.px / 8; 
        int y = touch.py / 8;
        
        drawListBlock();
        drawSearchButton(16, 4);
        
        if (x >= 4 && x <= 12 && y >= 4 && y <= 16) {
            selectorSubReddit(touch);
        }

        else if (x >= 16 && x <= 26 && y >= 4 && y <= 12) {
            //image_viewer("https%3A%2F%2Fcataas.com%2Fcat");
        }

        time_t raw;
        time(&raw);

        struct tm *t = localtime(&raw);

        char bufferTime[32];
        sprintf(bufferTime, "%02d:%02d:%02d",
            t->tm_hour,
            t->tm_min,
            t->tm_sec
        );

        drawText(mapBottom, 1, 1, bufferTime, 0);
    }
}

int main(void) {
    touchPosition touch;
    initializeVideoSystem();

    mainMenu(touch);

    return 0;
}