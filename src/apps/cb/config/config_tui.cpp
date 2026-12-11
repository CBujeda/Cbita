// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "config/config_tui.hpp"

#include <cbitui/cbitui.hpp>

#include <algorithm>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "config/completion_setup.hpp"
#include "config/rc_manager.hpp"
#include "config/rc_scanner.hpp"
#include "utils/cliCompletion.hpp"

namespace fs = std::filesystem;

namespace cb::config {

namespace {

class SizedPanel : public cbitui::Panel {
public:
    explicit SizedPanel(int prefHeight,
                        cbitui::BorderStyle border = cbitui::BorderStyle::None,
                        std::string title = "")
        : cbitui::Panel(border, std::move(title)), prefHeight_(prefHeight) {}

    cbitui::Size preferredSize() const override {
        return {0, prefHeight_};
    }

private:
    int prefHeight_;
};

std::string buildRcLabel(const RcFileInfo& rc) {
    std::ostringstream oss;
    oss << rc.displayName << " (" << Utils::CliCompletion::shellName(rc.shell) << ")";
    if (rc.isCurrentShell) {
        oss << " [actual]";
    }
    if (!rc.exists) {
        oss << " [se creará]";
    }
    if (rc.hasBinPath) {
        oss << " [PATH]";
    }
    if (rc.hasCompletion) {
        oss << " [COMP]";
    }
    return oss.str();
}

} // namespace

int runConfigTui(const fs::path& homeDir, const fs::path& binDir) {
    const bool cli11Available = Utils::CliCompletion::isAvailable();
    const std::string shellBinPath = formatPathForShell(binDir, homeDir);
    std::vector<RcFileInfo> rcFiles = scanShellRcFiles(homeDir, binDir);

    cbitui::Application app;

    cbitui::Window window(" Cbita - Configurador de entorno (cb config) ", cbitui::BorderStyle::Rounded);
    window.setLayout(std::make_unique<cbitui::VerticalLayout>(1, cbitui::Insets::all(1)));
    window.setBorderStyle(cbitui::Style{}.withForeground(cbitui::Color::Cyan()));
    window.setTitleStyle(cbitui::Style{}.withForeground(cbitui::Color::BrightCyan()).withBold());

    cbitui::Label lblBin(
        "Ruta bin detectada : " + shellBinPath,
        cbitui::Style{}.withForeground(cbitui::Color::White()));

    cbitui::Label lblCli11(
        cli11Available
            ? "Autocompletado     : CLI11.hpp disponible (activo)"
            : "Autocompletado     : CLI11.hpp no disponible (coloca include/CLI11.hpp y recompila)",
        cli11Available
            ? cbitui::Style{}.withForeground(cbitui::Color::Green())
            : cbitui::Style{}.withForeground(cbitui::Color::Yellow()));

    // Panel 1: Selección de archivos RC
    const int rcPanelHeight = std::max(3, static_cast<int>(rcFiles.size()) + 2);
    SizedPanel rcPanel(rcPanelHeight, cbitui::BorderStyle::Single, " 1. Archivos RC detectados ");
    rcPanel.setLayout(std::make_unique<cbitui::VerticalLayout>(0, cbitui::Insets::symmetric(0, 1)));
    rcPanel.setBorderStyle(cbitui::Style{}.withForeground(cbitui::Color::Blue()));
    rcPanel.setTitleStyle(cbitui::Style{}.withForeground(cbitui::Color::BrightBlue()).withBold());

    std::vector<std::unique_ptr<cbitui::Checkbox>> rcCheckboxes;
    rcCheckboxes.reserve(rcFiles.size());
    for (const auto& rc : rcFiles) {
        const bool defaultChecked = rc.hasManagedBlock || rc.isCurrentShell;
        auto cb = std::make_unique<cbitui::Checkbox>(buildRcLabel(rc), defaultChecked);
        rcPanel.add(cb.get());
        rcCheckboxes.push_back(std::move(cb));
    }

    // Panel 2: Opciones de configuración
    SizedPanel optPanel(4, cbitui::BorderStyle::Single, " 2. Opciones de configuración ");
    optPanel.setLayout(std::make_unique<cbitui::VerticalLayout>(0, cbitui::Insets::symmetric(0, 1)));
    optPanel.setBorderStyle(cbitui::Style{}.withForeground(cbitui::Color::Blue()));
    optPanel.setTitleStyle(cbitui::Style{}.withForeground(cbitui::Color::BrightBlue()).withBold());

    cbitui::Checkbox chkPath(
        "Añadir bin al PATH  (export PATH=\"" + shellBinPath + ":$PATH\")",
        true);

    cbitui::Checkbox chkCompletion(
        cli11Available
            ? "Crear y activar autocompletado de terminal (CLI11.hpp)"
            : "Activar autocompletado de terminal (no disponible sin CLI11.hpp)",
        cli11Available);
    if (!cli11Available) {
        chkCompletion.setEnabled(false);
    }

    optPanel.add(chkPath);
    optPanel.add(chkCompletion);

    // Panel 3: Botones de acción
    SizedPanel actionBar(1, cbitui::BorderStyle::None);
    actionBar.setLayout(std::make_unique<cbitui::HorizontalLayout>(2));

    cbitui::Button btnApply("Aplicar cambios");
    cbitui::Button btnRemove("Quitar bloque Cbita");
    cbitui::Button btnExit("Salir");

    actionBar.add(btnApply);
    actionBar.add(btnRemove);
    actionBar.add(btnExit);

    // Estado y ayuda
    cbitui::Label lblStatus(
        "Selecciona los archivos RC y opciones, luego pulsa [ Aplicar cambios ].",
        cbitui::Style{}.withForeground(cbitui::Color::BrightWhite()));
    lblStatus.setWrap(true);

    cbitui::Label lblHelp(
        "Controles: [Tab/↑/↓] Navegar   [Espacio/Enter] Marcar/Ejecutar   [Esc/q] Salir",
        cbitui::Style{}.withForeground(cbitui::Color::BrightBlack()));

    auto refreshLabels = [&]() {
        for (std::size_t i = 0; i < rcFiles.size(); ++i) {
            refreshRcFileStatus(rcFiles[i], homeDir, binDir);
            rcCheckboxes[i]->setLabel(buildRcLabel(rcFiles[i]));
        }
    };

    btnApply.onClick([&]() {
        const bool wantPath = chkPath.isChecked();
        const bool wantCompletion = cli11Available && chkCompletion.isChecked();

        if (!wantPath && !wantCompletion) {
            lblStatus.setStyle(cbitui::Style{}.withForeground(cbitui::Color::Yellow()));
            lblStatus.setText("Marca al menos una opción (PATH o autocompletado) antes de aplicar.");
            app.requestRedraw();
            return;
        }

        int selectedCount = 0;
        int updatedCount = 0;
        int unchangedCount = 0;
        int errorCount = 0;
        std::string lastError;
        std::string lastRcName;

        for (std::size_t i = 0; i < rcFiles.size(); ++i) {
            if (!rcCheckboxes[i]->isChecked()) {
                continue;
            }
            ++selectedCount;

            RcApplyOptions opts;
            opts.addPath = wantPath;
            opts.addCompletion = wantCompletion;
            opts.binDir = binDir;
            opts.homeDir = homeDir;

            if (wantCompletion) {
                CompletionSetupResult compRes = generateCompletionFile(binDir, rcFiles[i].shell);
                if (!compRes.ok) {
                    ++errorCount;
                    lastError = compRes.message;
                    continue;
                }
                opts.completionFile = compRes.filePath;
            }

            RcOperationResult op = applyToRcFile(rcFiles[i], opts);
            if (!op.ok) {
                ++errorCount;
                lastError = op.message;
            } else if (op.modified) {
                ++updatedCount;
                lastRcName = rcFiles[i].displayName;
            } else {
                ++unchangedCount;
            }
        }

        refreshLabels();

        if (selectedCount == 0) {
            lblStatus.setStyle(cbitui::Style{}.withForeground(cbitui::Color::Yellow()));
            lblStatus.setText("No hay ningún archivo RC seleccionado.");
        } else if (errorCount > 0) {
            lblStatus.setStyle(cbitui::Style{}.withForeground(cbitui::Color::Red()));
            lblStatus.setText("Error (" + std::to_string(errorCount) + "): " + lastError);
        } else if (updatedCount > 0) {
            lblStatus.setStyle(cbitui::Style{}.withForeground(cbitui::Color::Green()));
            lblStatus.setText("OK: " + std::to_string(updatedCount) +
                              " RC actualizado(s) con backup (.cbita.bak). Ejecuta: source " +
                              lastRcName);
        } else {
            lblStatus.setStyle(cbitui::Style{}.withForeground(cbitui::Color::Cyan()));
            lblStatus.setText("Sin cambios: los " + std::to_string(unchangedCount) +
                              " archivo(s) RC ya tenían esta configuración.");
        }
        app.requestRedraw();
    });

    btnRemove.onClick([&]() {
        int selectedCount = 0;
        int removedCount = 0;
        int errorCount = 0;
        std::string lastError;

        for (std::size_t i = 0; i < rcFiles.size(); ++i) {
            if (!rcCheckboxes[i]->isChecked()) {
                continue;
            }
            ++selectedCount;
            RcOperationResult op = removeFromRcFile(rcFiles[i]);
            if (!op.ok) {
                ++errorCount;
                lastError = op.message;
            } else if (op.modified) {
                ++removedCount;
            }
        }

        refreshLabels();

        if (selectedCount == 0) {
            lblStatus.setStyle(cbitui::Style{}.withForeground(cbitui::Color::Yellow()));
            lblStatus.setText("Selecciona al menos un archivo RC para limpiar.");
        } else if (errorCount > 0) {
            lblStatus.setStyle(cbitui::Style{}.withForeground(cbitui::Color::Red()));
            lblStatus.setText("Error: " + lastError);
        } else if (removedCount > 0) {
            lblStatus.setStyle(cbitui::Style{}.withForeground(cbitui::Color::Green()));
            lblStatus.setText("Bloque de Cbita eliminado de " + std::to_string(removedCount) +
                              " archivo(s) RC (con copia .cbita.bak).");
        } else {
            lblStatus.setStyle(cbitui::Style{}.withForeground(cbitui::Color::Cyan()));
            lblStatus.setText("Ninguno de los RC seleccionados tenía bloque gestionado por Cbita.");
        }
        app.requestRedraw();
    });

    btnExit.onClick([&]() {
        app.quit();
    });

    window.add(lblBin);
    window.add(lblCli11);
    window.add(rcPanel);
    window.add(optPanel);
    window.add(actionBar);
    window.add(lblStatus);
    window.add(lblHelp);

    app.onEvent([&](const cbitui::Event& ev) {
        if (ev.type != cbitui::EventType::Key) {
            return false;
        }
        const auto& ke = ev.key;
        if (ke.key == cbitui::Key::Escape ||
            (ke.key == cbitui::Key::Character && !ke.ctrl && !ke.alt &&
             (ke.character == 'q' || ke.character == 'Q'))) {
            app.quit();
            return true;
        }
        if (ke.key == cbitui::Key::ArrowDown || ke.key == cbitui::Key::ArrowRight) {
            app.focusNext();
            return true;
        }
        if (ke.key == cbitui::Key::ArrowUp || ke.key == cbitui::Key::ArrowLeft) {
            app.focusPrevious();
            return true;
        }
        return false;
    });

    app.setRoot(window);

    if (!app.init(true)) {
        std::cerr << "Error al iniciar la interfaz CbitUI: " << app.lastError() << '\n'
                  << "Ejecuta 'cb config' en una terminal interactiva o usa 'cb status'.\n";
        return 1;
    }

    return app.run();
}

} // namespace cb::config
