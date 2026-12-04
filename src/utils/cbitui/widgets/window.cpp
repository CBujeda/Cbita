#include "cbitui/widgets/window.hpp"

#include "cbitui/layout/vertical_layout.hpp"

namespace cbitui {

Window::Window(std::string title, BorderStyle border)
    : Panel(border, std::move(title)) {
    borderStyle_ = Style{}.withForeground(Color::Cyan());
    titleStyle_ = Style{}.withForeground(Color::BrightWhite()).withBold();
    setLayout(std::make_unique<VerticalLayout>(1, Insets::symmetric(1, 2)));
}

} // namespace cbitui
