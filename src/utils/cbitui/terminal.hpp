#ifndef TERMINAL_HPP
#define TERMINAL_HPP

#include <string>
#include <iostream>

namespace cbitui{

    /**
    *    @brief Clase la cual da las operaciones basicas para establecer control
    *    de la terminal del SO
    */
    class Terminal{
        public:
        
        /**
        *    @brief Metodo el cual limpia la pantalla de
        *    la terminal
        */
        static void clear();
        
        /**
        *    @brief Coloca el cursor en una posición determinada
        *
        *    @param row     : Fila de destino, empieza en 1
        *    @param column  : Columna de destino, empieza en 1
        */
        static void setCursorPosition(int row, int column);
        
        /**
        *    @brief Oculta el cursor de la terminal
        */
        static void hideCursor();
        
        /**
        *    @brief Muestra el cursor de la terminal
        */
        static void showCursor();
        
        /**
        *    @brief Escribe el texto en la posición actual del cursor
        *
        *    @param text  : Texto que se mostrara por la terminal
        */
        static void write(const std::string& text);
        
    };
    
}



#endif