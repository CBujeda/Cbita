
#include "utils/cbitui/terminal_session.hpp"


namespace cbitui{
    
        
        TerminalSession::TerminalSession(){
            if(!isatty(STDIN_FILENO)){    // Comprobamos que la entrada estandar esta conectada a la terminal
                error_ = "La entrada estandar no esta conectada a la terminal";
                return;
            }
            if(tcgetattr(STDIN_FILENO, &originalSettings_) == -1){    // Guardamos configuración original
                error_ = "No se pudo obtener la configuración de la terminal";
                return;
            }
            
            termios newSettings = originalSettings_;    // Vamos a modificar desde la configuración original
            newSettings.c_lflag &= ~(ICANON | ECHO);    // Desactivamos el modo canonico y eco de los carácteres
            
            newSettings.c_cc[VMIN] = 1;                 // Leemos al menos un caracter (Las leturas bloqueantes de esta entrada pueden esperar hasta recibir al menos un byte)
            newSettings.c_cc[VTIME] = 0;                // no usamos el temporizador
            
            if(tcsetattr(STDIN_FILENO, TCSAFLUSH, &newSettings) ==  -1    ){
                error_ = "No se pudo modificar la configuración de la consola";
                return;
            }
            
            active_ = true;
            
            Terminal::hideCursor();
            
        }
        
        TerminalSession::~TerminalSession(){
            if(!active_){
                return;
            }
            // Restauramos configuración orifinal
            tcsetattr(STDIN_FILENO, TCSAFLUSH, &originalSettings_);
            Terminal::showCursor();
        }
        
        bool TerminalSession::isActive() const{
            return active_;
        }
        
        const std::string& TerminalSession::getError() const{
            return error_;
        }
    
}