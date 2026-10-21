#ifndef INPUT_HPP
#define INPUT_HPP

#include "key.hpp"
#include <poll.h>
#include <unistd.h>
#include <cerrno>
#include <string>
#include <sys/poll.h>
#include <unistd.h>


namespace cbitui {
    
    
    class Input {
        public:
        
        
        /**
        *    @brief Espera hasta recibir una tecla y la devuelve.
        *
        *    @return El evento correspondiente a la tecla recibida
        */
        KeyEvent readKey();
        
        /**
        *    @brief Lee exactamente un byte de la entrada estandar
        *           Nota: Espera indefinida    
        *
        *    @param byte Variable donde se almacena el byte.
        *
        *    @return true si se ha leido un byte; false si se produce un
        *            error o se alcanza el fin de la entrada
        */
        static bool readByte(char& byte);  
        
        
        /**
        *    @brief Intenta leer un byte durante un tiempo determinado
        *
        *    @param byte Varable donde se almacena el byte
        *    @param timeoutMs Tiempo maximo de espera en Ms
        *    @return true si se ha recibido un byte
        *    
        */
        static bool readByteWithTimeOut(char& byte, int timeoutMs);
        
        /**
        *    @brief  convierte un codigo de control en su evento
        *            correspondiente
        */
        static KeyEvent makeKey(Key key);
        
        /**
        *    @brief Interpreta una secuencia de escape CSI
        *     
        *    Recibe la secuencia sin el prefijo ESC [
        */
        static KeyEvent parseCSIsecuence(const std::string &sequence);
        
    };
    
}


#endif