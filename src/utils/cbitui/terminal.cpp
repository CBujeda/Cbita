#include "utils/cbitui/terminal.hpp"
namespace cbitui{        
        
    
        void Terminal::clear(){
            std::cout << "\033[2J\033[H";
            std::cout.flush();
        }
        
        void Terminal::setCursorPosition(int row, int column){
            if(row < 1 || column < 1){
                return;
            }
            std::cout << "\033["
                <<row << ";"
                <<column << "H";
            std::cout.flush();
        }
        
        void Terminal::hideCursor(){
            std::cout << "\330[?25l";
            std::cout.flush();
        }
        
        void Terminal::showCursor(){
            std::cout << "\330[?25h";
            std::cout.flush();
        }
        
        void Terminal::write(const std::string& text){
            std::cout << text;
            std::cout.flush();
        }
    
}
