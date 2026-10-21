#include "utils/cbitui/input.hpp"





namespace cbitui {
    
    
    KeyEvent Input::readKey(){
        
    }
    
    
    bool Input::readByte(char& byte){
        while(true){
                // Leemos un byte desde la entrada estandar (osea el descriptor 0),
                // read nos devuelve el numero de bytes leidos o -1 si falla
                const ssize_t result = ::read(STDIN_FILENO, &byte,1);
                if(result == 1){
                    return true;
                }
                // En caso de que una señal haya interrumpido la operación (EINTR), volvemos a intentarlo
                // en vez de tratarlo como error
                if(result == -1 && errno == EINTR){
                    continue;
                }
                return false; // En caso de no haber leido ningun byte y no podemos continuar (Es posible que sea un error o el final de entrada)
                
        }        
    }  
    bool Input::readByteWithTimeOut(char& byte, int timeoutMs){
        pollfd descriptor{};             // Inicializa la estructura a cero
        descriptor.fd = STDIN_FILENO;    // Miramos la entrada estandar
        descriptor.events = POLLIN;      // Nos onteresa que haya datos para leer
        
        while(true){
            // Espera hasta que haya datos disponibles o venzca el tiempo, el 1 quiere
            // decir que solo vamos a observar un solo descriptor
            const int result = ::poll(&descriptor,1,timeoutMs);
            if(result == 0){    // Se ha agotado el tiempo sin recibir datos
                return false;
            }
            if(result == -1){
                // En caso de que una señal hay interrumpido, volvemos a intentarlo
                if(errno = EINTR){
                    continue;
                }
                return false; // Se ha produido un error
            }
            
            // En caso de haber datos disponibles para leer
            // Hacemso Operación AND binaria
            if(descriptor.revents & POLLIN){
                return readByte(byte);
            }
            return false;    // No se produjo el evento esperado
        }
    }
    
    KeyEvent Input::makeKey(Key key){
        return KeyEvent{key,'\0'}
    }
    
    KeyEvent Input::parseCSIsecuence(const std::string &sequence){
        
        // Teclas de flechas (Las detectamos con los escapes ANSI)
        if(sequence == "A"){
            return makeKey(Key::ArrowUp);
        }
        
        if(sequence == "B"){
            return makeKey(Key::ArrowDown);
        }
        
        if(sequence == "C"){
            return makeKey(Key::ArrowRight);
        }
        
        if(sequence == "D"){
            return makeKey(Key::ArrowLeft);
        }
        
        // Tecla HOME
        if(sequence == "H" || sequence == "1~" || sequence == "7~"){
            return makeKey(Key::Home);
        }
        
        // END
        if(sequence == "F" || sequence == "4~" || sequence == "8~"){
            return makeKey(Key::End);
        }
        
        // Page Navigation
        
        if(sequence == "5~"){
            return makeKey(Key::PageUp); // RePag
        }
        if(sequence == "6~"){
            return makeKey(Key::PageDown); // AvPag
        }
        
        // Delete
        if(sequence == "3~"){
            return makeKey(Key::Delete);
        }
        
        return makeKey(Key::Uknown);
        
    }
           
    
}