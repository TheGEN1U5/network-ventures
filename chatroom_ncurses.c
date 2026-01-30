#include <ncurses.h>
#include <poll.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>

#define MAX_INPUT 1024

// Globals for easier cleanup
WINDOW *history_win;
WINDOW *input_win;
WINDOW *input_sub_win; // The actual writable area inside the box

void cleanup() {
    endwin();
}

void init_ncurses() {
    initscr();
    cbreak();               // No buffering, pass signals (Ctrl+C exits by default)
    noecho();               // Don't auto-print keys
    curs_set(1);            // Show cursor
    keypad(stdscr, TRUE);   // Enable special keys (arrows, F-keys)
}

void setup_windows() {
    int h_height = LINES - 5;
    int i_height = 5;

    // 1. History Window (Top)
    history_win = newwin(h_height, COLS, 0, 0);
    scrollok(history_win, TRUE); // Enable scrolling
    // Optional: Draw a separator line at the bottom of history
    wattron(history_win, A_DIM);
    mvwhline(history_win, h_height - 1, 0, ACS_HLINE, COLS);
    wattroff(history_win, A_DIM);

    // 2. Input Window Container (Bottom - holds the border)
    input_win = newwin(i_height, COLS, h_height, 0);
    box(input_win, 0, 0);
    wrefresh(input_win);

    // 3. Input Sub-Window (The safe typing area inside the border)
    // Height-2 and Width-2 to fit inside the box
    input_sub_win = derwin(input_win, i_height - 2, COLS - 2, 1, 1);
    keypad(input_sub_win, TRUE); // Important for reading keys inside this window

    wrefresh(history_win);
    wrefresh(input_sub_win);
}

int main() {
    init_ncurses();
    atexit(cleanup); // Ensure cleanup happens on exit
    setup_windows();

    struct pollfd fds[2];
    fds[0].fd = STDIN_FILENO;
    fds[0].events = POLLIN;

    char input_buf[MAX_INPUT];
    int buf_idx = 0;
    memset(input_buf, 0, MAX_INPUT);

    wprintw(history_win, "System: Chat UI Initialized. Type /quit to exit.\n");
    wrefresh(history_win);

    int running = 1;
    while (running) {
        // Poll for events (timeout -1 = infinite wait)
        if (poll(fds, 1, -1) == -1) {
            break;
        }

        if (fds[0].revents & POLLIN) {
            // Read from the specific window to handle keypad/ncurses translation
            int ch = wgetch(input_sub_win);

            if (ch == '\n' || ch == KEY_ENTER) {
                // --- ENTER PRESSED ---
                if (buf_idx > 0) {
                    input_buf[buf_idx] = '\0';

                    // Check for quit command
                    if (strcmp(input_buf, "/quit") == 0) {
                        running = 0;
                        break;
                    }

                    // 1. Move text to history
                    // (Here is where you would also send(sockfd, input_buf...))
                    wprintw(history_win, "You: %s\n", input_buf);
                    wrefresh(history_win);

                    // 2. Clear Input Buffer & Screen
                    memset(input_buf, 0, MAX_INPUT);
                    buf_idx = 0;
                    wclear(input_sub_win);
                    wmove(input_sub_win, 0, 0); // Reset cursor
                    wrefresh(input_sub_win);
                }
            }
            else if (ch == KEY_BACKSPACE || ch == 127 || ch == '\b') {
                // --- BACKSPACE HANDLING ---
                if (buf_idx > 0) {
                    buf_idx--;
                    // Visual delete: move back, print space, move back again
                    mvwaddch(input_sub_win, 0, buf_idx, ' ');
                    wmove(input_sub_win, 0, buf_idx);
                    wrefresh(input_sub_win);
                }
            }
            else if (isprint(ch)) {
                // --- REGULAR TYPING ---
                if (buf_idx < MAX_INPUT - 1 && buf_idx < COLS - 4) {
                    input_buf[buf_idx++] = ch;
                    waddch(input_sub_win, ch); // Echo to screen
                    wrefresh(input_sub_win);
                }
            }
        }
    }

    return 0;
}