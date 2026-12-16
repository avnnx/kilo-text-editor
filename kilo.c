/* includes */

#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h> 
#include <unistd.h>
#include <termios.h>
#include <ctype.h>
#include <errno.h>
#include <sys/ioctl.h>

/* defines */

#define CTRl_KEY(k) ((k) & 0x1f)

struct editorconfig{

  int screenrows;
  int screencols;
  struct termios orig_termios; 

  }; 

/* append buffer */

struct abuf {

  char *b; 
  int len; 

};

#define ABUF_INIT {NULL , 0}


struct editorconfig E; 

/* function prototypes */

int main();
void enablerawmode(); 
void disablerawmode(); 
void die(const char *);   
char editorreadkey();
void editorprocesskeypress();
void editorRefreshscreen();
void editordrawrows(struct abuf *);
int getwindowsize(int * , int *);
int getcursorposition(int * , int *); 
void initeditor(); 
void abappend(struct abuf * , const char * , int); 
void abFree(struct abuf *); 


/* init */

int main(){

    enablerawmode(); 
    initeditor();

  while (1) { 

    editorRefreshscreen(); 
    editorprocesskeypress(); 

    }
  return 0; 
  }


void disablerawmode(){

  tcsetattr(STDIN_FILENO, TCSAFLUSH , &E.orig_termios); 

  }


void enablerawmode(){
    
  if(tcgetattr(STDIN_FILENO, &E.orig_termios) == -1) {

    die("tcgetattr"); 

  atexit(disablerawmode); 

  }

    struct termios raw = E.orig_termios; 

    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON); 

    raw.c_oflag &= ~(OPOST); 
    raw.c_cflag |= (CS8); 
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);

    raw.c_cc[VMIN] = 0; 
    raw.c_cc[VTIME] = 1;


    if(tcsetattr(STDIN_FILENO, TCSAFLUSH , &raw) == -1) {

      die("tcsetattr"); 
    }

}

void die(const char *s) {


  write(STDOUT_FILENO , "\x1b[2J", 4); 
  write(STDOUT_FILENO , "\x1b[H", 3); 

  perror("s"); 
  exit(1); 

}

char editorreadkey() {
  // this one is for editor funcions like search and all. 
  
  int nread;

  char c; 
  while ((nread = read(STDIN_FILENO , &c , 1) ) != 1 ) {
    if (nread == -1 && errno != EAGAIN) {

      die("read"); 
    }
    return c;
  }

}

// input 
//
 void editorprocesskeypress() {

   char c = editorreadkey(); 

   switch (c) {

     case CTRl_KEY('q'):
       write(STDOUT_FILENO, "\x1b[2J", 4); 
       write(STDOUT_FILENO, "x1b[H", 3); 
       exit(0);
       break; 
   }
 }

void editorRefreshscreen(){

  struct abuf ab = ABUF_INIT; 

  abappend(&ab , "\x1b[2J", 4); 
  abappend(&ab , "\x1b[H", 3); 

  editordrawrows(&ab); 

  abappend(&ab , "\x1b[H", 3); 

  write(STDOUT_FILENO, ab.b , ab.len); 

  abFree(&ab); 

 

}
void editordrawrows(struct abuf *ab){

  int y;

  for (y = 0;y < E.screenrows;y++) {

    abappend(ab , "~" , 1); 

    if (y < E.screenrows - 1) {

      abappend(ab, "\r\n", 2); 
      }
    }
  }


int getwindowsize(int *rows , int *cols){
 
  struct winsize ws;

  if (ioctl(STDOUT_FILENO , TIOCGWINSZ , &ws) == -1 || ws.ws_col == 0) {

    if (write(STDOUT_FILENO , "\x1b[999C\x1b[999B" , 12) != 12) {

      return getcursorposition(rows , cols);

    }
  }

  else {
    *cols = ws.ws_col; 
    *rows = ws.ws_row; 

    return 0;
  }

  return 0;

   }


int getcursorposition(int *rows , int *cols){

  char buf[32]; 
  unsigned int i = 0; 

  
  if (write(STDOUT_FILENO, "\x1b[6n" , 4) != 4) {

    return -1;
  }

  while (i < sizeof(buf) - 1) {

    if (read(STDIN_FILENO, &buf[i], 1) != 1) {
      break; 
    }

    if (buf[i] == 'R') {
      break; 
    }

    i++; 


  }

  buf[i] = '\0'; 

  if (buf[0] != '\x1b' || buf[1] != '[') {

    return -1;

  }

  if (sscanf(&buf[2], "%d:%d", rows , cols) != 2) {
    
    // here &buf[2] , will not stop at just the char &buf[2]

    return -1;
  }

  return 0;
 
}




void initeditor(){

  if (getwindowsize(&E.screenrows , &E.screencols) == -1 ) {

    die("getwindowsize");
  }
}

void abappend( struct abuf *ab , const char *s , int len) {

  char *new = realloc(ab -> b , ab -> len + len);

  if (new = NULL) {
    return ;
  }

  ab -> b = new; 
  ab -> len += len; 

}

void abFree(struct abuf *ab){

  free(ab -> b);

}


