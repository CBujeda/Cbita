#ifndef TERMINAL_SESSION_HPP
#define TERMINAL_SESSION_HPP

#include "utils/cbitui/terminal.hpp"
#include <termios.h>
#include <unistd.h>
#include <string>

namespace cbitui{
    
    /**
    *    @brief Gestiona de forma temporal el modo de funcionamiento
    *    de la terminal
    */
    class TerminalSession{
        
        public:
        
        TerminalSession();
        ~TerminalSession();
        
        // Impedimos copiar una session para evitar restauraciones duplicadas
        TerminalSession(const TerminalSession&) = delete;
        TerminalSession& operator=(const TerminalSession&) = delete;
        
        /**
        *    @brief Indica si la sesión se ha iniciado de forma correcta
        */
        bool isActive() const;
        
        /**
        *    @brief Devuelve un mensaje de error de inicialización
        *    en caso de no haber errores devuelve una cadena vacia
        */
        const std::string& getError() const;
        
        
        private:
        
        // Para restaurar la ventana cuando el objeto deje de existir
        termios originalSettings_{};
        
        bool active_ = false;
        
        std::string error_;
        
    };
    
}


#endif