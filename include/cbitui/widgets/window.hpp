#ifndef CBITUI_WIDGETS_WINDOW_HPP
#define CBITUI_WIDGETS_WINDOW_HPP

#include "cbitui/widgets/panel.hpp"

#include <string>

namespace cbitui {

/**
 * @brief Ventana principal o secundaria con marco, título y layout vertical por defecto.
 */
class Window : public Panel {
public:
    explicit Window(std::string title = "", BorderStyle border = BorderStyle::Rounded);
};

} // namespace cbitui

#endif
