#include <stdio.h>
#include <sys/ioctl.h>
#include <signal.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>
#include <unistd.h>
#include <sys/select.h>
#include <termios.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct{
    int alive;
    int width;
    int height;
    float fps;
    float updateSpeed;
    char **grid;
} Canvas;

void emptyCanvas(Canvas *canvas);
void redrawCanvas(Canvas canvas);
void sleepMS(int milliseconds);

void allocateCanvas(int width, int height, Canvas *canvas);
void deallocateCanvas(Canvas *canvas);

void drawStartText(int newestScore, Canvas *canvas);
void drawDino(int x, int y, int state, Canvas *canvas);
void drawGround(int gameSpeed, Canvas *canvas);
void drawScore(int score, int highscore, Canvas *canvas);
void drawStick(int x, int y, int height, Canvas *canvas);
void drawBird(int x, int y, Canvas *canvas);

void *drawThread(void *args);
void *mainThread(void *args);
void *keyboardThread(void *args);

int getch();
int kbhit();
void reset_terminal_mode();
void set_conio_terminal_mode();

int main(void){

    srand(time(NULL));

    set_conio_terminal_mode();  

    struct winsize sz;
    ioctl(0, TIOCGWINSZ, &sz);

    Canvas canvas;
    allocateCanvas(sz.ws_row, sz.ws_col, &canvas);
    canvas.alive = 1;
    canvas.width = sz.ws_row;
    canvas.height = sz.ws_col;
    canvas.fps = 20.0;
    canvas.updateSpeed = 16.0;

    emptyCanvas(&canvas);

    pthread_t thread_id;
    pthread_create(&thread_id, NULL, mainThread, &canvas);

    pthread_exit(NULL);

    return 0;
}

void *drawThread(void *args){
    Canvas *canvas = (Canvas *)args;

    while(canvas->alive){
        redrawCanvas(*canvas);

        sleepMS(1000/canvas->fps);
    }

    return NULL;
}

void *mainThread(void *args){
    Canvas *canvas = (Canvas *)args;

    char *keyboardCharPressed;
    keyboardCharPressed = malloc(sizeof(char));
    *keyboardCharPressed = '*';

    pthread_t thread_id1, thread_id2;
    pthread_create(&thread_id1, NULL, drawThread, canvas);
    pthread_create(&thread_id2, NULL, keyboardThread, keyboardCharPressed);

    int dinoRunning = 0;

    int score = 0;
    int highscore = 0;

    int gameSpeed = 0;

    int dinoX = 10;
    float dinoY = 0;
    float dinoSpeedY = 1;
    float dinoAccY = 1;

    int state = 1;

    int enemy = 0;

    int stickX = canvas->height/1.5;
    int stickHeight = 4;
    int stickY = canvas->width-stickHeight-2;

    while(canvas->alive){
        if(*keyboardCharPressed == 'q'){
            canvas->alive = 0;
            break;
        }

        emptyCanvas(canvas);

        if(dinoRunning == 0){
            drawStartText(score, canvas);
        }

        switch(*keyboardCharPressed){
            case 'w':
                state = 2;

                // Jump.
                if(dinoY == canvas->width-2-7){
                    dinoAccY = -2;

                    // Play sound.
                    printf("\a");
                }
                
                break;
            case 's':
                state = 3;
                break;
            case 'd':
                if(dinoRunning == 0){
                    dinoRunning = 1;
                    gameSpeed = 2;
                    score = 0;
                }
                break;
        }
        *keyboardCharPressed = '*';

        // Gravity.
        if(dinoAccY < 1){
            dinoAccY += 0.5;
        }

        // Dino physics.
        dinoSpeedY += dinoAccY;
        dinoY += dinoSpeedY;

        // To make Dino land on the grass.
        if(dinoY+7 > canvas->width-2){
            dinoY = canvas->width-2-7;
            dinoSpeedY = 0;
        }

        // Make Dino run.
        if(state == 1){
            state = 2;
        }else if(state == 2){
            state = 1;
        }


        stickX -= gameSpeed;
        if(stickX < -3){
            score += 100;
            if(score%600 == 0 && gameSpeed < 8){
                gameSpeed += 1;
            }
            stickX = canvas->height + rand()%40;
            enemy = rand()%2 ? 0 : 1;
        }

        if(enemy == 0){
            if(stickX < dinoX+11 && stickX > dinoX && stickY < dinoY+5){
                dinoRunning = 0;
                gameSpeed = 0;
                stickX = canvas->height/1.5;
            }
        }else{
            int tmpDinoY = dinoY;
            if(state == 3){
                tmpDinoY = dinoY+2;
            }
            if(stickX < dinoX+15 && stickX > dinoX && (stickY-3) >= tmpDinoY && (stickY-3) < dinoY+5){
                dinoRunning = 0;
                gameSpeed = 0;
                stickX = canvas->height/1.5;
            }
        }
        


        // Drawing.
        drawDino(dinoX, (int)dinoY, state, canvas);
        drawGround(gameSpeed, canvas);

        drawScore(score, highscore, canvas);

        if(stickX > 0 && stickX < canvas->height){
            if(enemy == 0){
                drawStick(stickX, stickY, stickHeight, canvas);
            }else{
                drawBird(stickX, stickY-3, canvas);
            }
        }

        *keyboardCharPressed = '*';

        if(score > highscore){
            highscore = score;
        }

        sleepMS(1000/canvas->updateSpeed);
    }


    deallocateCanvas(canvas);
    free(keyboardCharPressed); 

    return NULL;
}

void *keyboardThread(void *args){
    char ch = 'w';
    while(ch != 'q'){
        if(kbhit()){
            ch = getch();

            *((char *)args) = ch;

            if(ch == 'q'){
                break;
            }
        }
    }
    return NULL;
}

void allocateCanvas(int width, int height, Canvas *canvas){
    canvas->grid = calloc(width, sizeof(char *));

    for(int i = 0; i < width; i++){
        canvas->grid[i] = calloc(height, sizeof(char));
    }
}

void deallocateCanvas(Canvas *canvas){
    for(int i = 0; i < canvas->width; i++){
        free(canvas->grid[i]);
    }
    free(canvas->grid);
}

void emptyCanvas(Canvas *canvas){
    for(int i = 0; i < canvas->width; i++){
        for(int j = 0; j < canvas->height; j++){
            canvas->grid[i][j] = ' ';
        }
    }
}

void redrawCanvas(Canvas canvas){
    // Clear screen.
    printf("\e[2J");

    putchar('\r');
        
    for(int i = 0; i < canvas.width; i++){
        for(int j = 0; j < canvas.height; j++){
            char c  = canvas.grid[i][j];
            switch(c){
                case '@':
                    printf("%s%c%s", "\x1B[31m", c, "\x1B[37m");
                    break;
                case 'W':
                case '|':
                case '/':
                case '\\':
                    printf("%s%c%s", "\x1B[32m", canvas.grid[i][j], "\x1B[37m");
                    break;
                case '#':
                case '~':
                    printf("%s%c%s", "\x1B[33m", c, "\x1B[37m");
                    break;
                default:
                    putchar(c);
            }
        }
        putchar('\n');
        putchar('\r');
    }
}

void drawStartText(int newestScore, Canvas *canvas){
    char *tmp1 = "======== ASCII DINO ========"; 
    char *tmp2 = "     Press <d> to start    ";
    char *tmp3 = "     Press <w> to jump     ";
    char *tmp4 = "     Press <s> to duck     ";
    char *tmp5 = "     Press <q> to quit     ";
    char *tmp6 = "============================";

    for(int i = 0; i < strlen(tmp1); i++){
        canvas->grid[5][canvas->height/2-strlen(tmp1)/2+i] = tmp1[i];
        canvas->grid[6][canvas->height/2-strlen(tmp1)/2+i] = tmp2[i];
        canvas->grid[7][canvas->height/2-strlen(tmp1)/2+i] = tmp3[i];
        canvas->grid[8][canvas->height/2-strlen(tmp1)/2+i] = tmp4[i];
        canvas->grid[9][canvas->height/2-strlen(tmp1)/2+i] = tmp5[i];
        canvas->grid[10][canvas->height/2-strlen(tmp1)/2+i] = tmp6[i];
    }
}


// <x> and <y> is the top left of dino.
// <state> = 1 : Standing dino leg state 1.
// <state> = 2 : Standing dino leg state 2.
// <state> = 3 : Ducking dino.
void drawDino(int x, int y, int state, Canvas *canvas){

    static char standingDino[6][16] = {
        {"         ###### "},
        {"        #0######"},
        {"        ####    "},
        {" #   ########   "},
        {" ##########     "},
        {"    #####       "},
    };
    // Dino's two different leg states.
    static char legState1[] = {"     #  #       "};
    static char legState2[] = {"    #  #        "};

    static char duckingDino[5][20] = {
        {"#             ######"},
        {"###############0####"},
        {"   #################"},
        {"     ######         "},
        {"    #               "},
    };

    if(state == 3){

        // Draw ducking dino.
        for(int i = 0; i < 5; i++){
            for(int j = 0; j < (sizeof(duckingDino[i])/sizeof(char)); j++){
                canvas->grid[y+i+2][x+j] = duckingDino[i][j];
            }
        }
    }else{
        // Draw standing dino.
        for(int i = 0; i < 6; i++){
            for(int j = 0; j < (sizeof(standingDino[i])/sizeof(char)); j++){
                canvas->grid[y+i][x+j] = standingDino[i][j];
            }
        } 

        // Draw legs.
        if(state == 1){
            for(int i = 0; i < 9; i++){
                canvas->grid[y+6][x+i] = legState1[i]; 
            }
        }else{ // state == 2
            for(int i = 0; i < 8; i++){
                canvas->grid[y+6][x+i] = legState2[i]; 
            }
        }
    }  
}

void drawBird(int x, int y, Canvas *canvas){
    char tmp[] = "0##";

    for(int i = 0; i < 3; i++){
        canvas->grid[y][x+i] = tmp[i];
    }
}

void drawStick(int x, int y, int height, Canvas *canvas){
    for(int i = 0; i < height; i++){
        canvas->grid[y+i][x] = '|';
    }
    canvas->grid[y][x] = '@';
    canvas->grid[y+2][x-1] = '\\';
    canvas->grid[y+3][x+1] = '/';
    canvas->grid[y+2][x+2] = '/';
}

void drawScore(int score, int highscore, Canvas *canvas){
    char scoreArr[20] = "Score: ";
    char highscoreArr[20] = "Best: ";

    sprintf(scoreArr+strlen(scoreArr), "%d", score);
    sprintf(highscoreArr+strlen(highscoreArr), "%d", highscore);

    for(int i = 0; i < strlen(scoreArr); i++){
        canvas->grid[2][4+i] = scoreArr[i];
    }  

    for(int i = 0; i < strlen(highscoreArr); i++){
        canvas->grid[3][4+i] = highscoreArr[i];
    }  
}


void drawGround(int gameSpeed, Canvas *canvas){
    // Used to move flowers.
    static unsigned int dx = 0;

    for(int i = 0; i < canvas->height; i++){
        // Draw grass(X) layer.
        canvas->grid[canvas->width-2][i] = 'W';

        // Draw worm(~) layer.
        canvas->grid[canvas->width-1][i] = ((i+dx)%(6+gameSpeed*gameSpeed) == 0) ? '~' : ' ';
    }

    dx += gameSpeed;
}


void sleepMS(int milliseconds){
    struct timespec ts;
    ts.tv_sec = milliseconds / 1000;
    ts.tv_nsec = (milliseconds % 1000) * 1000000;
    nanosleep(&ts, NULL);
}


struct termios orig_termios;
void reset_terminal_mode(){
    tcsetattr(0, TCSANOW, &orig_termios);
}


void set_conio_terminal_mode(){
    struct termios new_termios;

    /* take two copies - one for now, one for later */
    tcgetattr(0, &orig_termios);
    memcpy(&new_termios, &orig_termios, sizeof(new_termios));

    /* register cleanup handler, and set the new terminal mode */
    atexit(reset_terminal_mode);
    cfmakeraw(&new_termios);
    tcsetattr(0, TCSANOW, &new_termios);
}


int kbhit(){
    struct timeval tv = { 0L, 0L };
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(0, &fds);
    return select(1, &fds, NULL, NULL, &tv) > 0;
}


int getch(){
    int r;
    unsigned char c;
    if ((r = read(0, &c, sizeof(c))) < 0) {
        return r;
    } else {
        return c;
    }
}
