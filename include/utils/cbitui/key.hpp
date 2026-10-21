#ifndef KEY_HPP
#define KEY_HPP



namespace cbitui{
    
    
    
    
    enum class Key{
        Character,
        Enter,
        Tab,
        Ecape,
        Backspace,
        Delete,
        
        ArrowUp,
        ArrowDown,
        ArrowLeft,
        ArrowRight,
        
        Home,
        End,
        PageUp,
        PageDown,
        
        Uknown      
        
    };
    
    /**
    * @brief Representa una tecla recibida
    * 
    * Si key == keyCharacter, character contiene el byte correspondiente
    * al caracter recibido.
    *
    * Nota: solo para caracteres ASCII
    */
    struct KeyEvent {       
        Key key = Key::Uknown;
        char character = '\0';
    
    };
    
    
    
}


#endif