#pragma once

/// oflike-metal Events - openFrameworks API compatible event types and constants
/// Provides key constants, event structs, and related types

#include <string>
#include <vector>
#include "../math/ofVec2f.h"

// ============================================================================
// Key Constants - Match openFrameworks key codes
// ============================================================================

// Special keys (ASCII control codes and special keys)
constexpr int OF_KEY_RETURN     = 13;   // Return/Enter
constexpr int OF_KEY_ESC        = 27;   // Escape
constexpr int OF_KEY_TAB        = 9;    // Tab
constexpr int OF_KEY_BACKSPACE  = 8;    // Backspace
constexpr int OF_KEY_DEL        = 127;  // Delete (forward delete)

// Arrow keys (using macOS virtual key codes - will be mapped by input handler)
// These match openFrameworks' key code assignments
constexpr int OF_KEY_LEFT       = 57419;  // Left arrow
constexpr int OF_KEY_RIGHT      = 57421;  // Right arrow
constexpr int OF_KEY_UP         = 57357;  // Up arrow
constexpr int OF_KEY_DOWN       = 57359;  // Down arrow

// Function keys
constexpr int OF_KEY_F1         = 57344;
constexpr int OF_KEY_F2         = 57345;
constexpr int OF_KEY_F3         = 57346;
constexpr int OF_KEY_F4         = 57347;
constexpr int OF_KEY_F5         = 57348;
constexpr int OF_KEY_F6         = 57349;
constexpr int OF_KEY_F7         = 57350;
constexpr int OF_KEY_F8         = 57351;
constexpr int OF_KEY_F9         = 57352;
constexpr int OF_KEY_F10        = 57353;
constexpr int OF_KEY_F11        = 57354;
constexpr int OF_KEY_F12        = 57355;

// Page/navigation keys
constexpr int OF_KEY_PAGE_UP    = 57371;
constexpr int OF_KEY_PAGE_DOWN  = 57372;
constexpr int OF_KEY_HOME       = 57362;
constexpr int OF_KEY_END        = 57365;
constexpr int OF_KEY_INSERT     = 57351;

// Modifier keys (for key combinations)
constexpr int OF_KEY_SHIFT      = 0x0100;
constexpr int OF_KEY_CONTROL    = 0x0200;
constexpr int OF_KEY_ALT        = 0x0400;
constexpr int OF_KEY_SUPER      = 0x0800;  // Command key on macOS
constexpr int OF_KEY_COMMAND    = OF_KEY_SUPER;

// ============================================================================
// Mouse Button Constants
// ============================================================================

constexpr int OF_MOUSE_BUTTON_LEFT   = 0;
constexpr int OF_MOUSE_BUTTON_MIDDLE = 1;
constexpr int OF_MOUSE_BUTTON_RIGHT  = 2;

// Aliases
constexpr int OF_MOUSE_BUTTON_1 = OF_MOUSE_BUTTON_LEFT;
constexpr int OF_MOUSE_BUTTON_2 = OF_MOUSE_BUTTON_MIDDLE;
constexpr int OF_MOUSE_BUTTON_3 = OF_MOUSE_BUTTON_RIGHT;

// ============================================================================
// Event Structures
// ============================================================================

/// \brief Information about a file drag event
/// \details Contains the list of dragged file paths and the drop position
struct ofDragInfo {
    /// List of file paths that were dragged
    std::vector<std::string> files;

    /// Position where the files were dropped
    oflike::ofVec2f position;
};

/// \brief Touch event information
/// \details Contains information about a touch point
struct ofTouchEventArgs {
    int id;         ///< Touch ID (for multi-touch)
    float x;        ///< X position
    float y;        ///< Y position
    int type;       ///< Touch type (0=began, 1=moved, 2=ended, 3=cancelled)
    float force;    ///< Pressure (if available, 0.0-1.0)
};
