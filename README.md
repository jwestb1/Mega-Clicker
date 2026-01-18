# Mega Clicker ???

![Platform](https://img.shields.io/badge/platform-Windows-0078d7.svg)
![Language](https://img.shields.io/badge/language-C%2B%2B-00599C.svg)
![License](https://img.shields.io/badge/license-MIT-green.svg)

**Mega Clicker** is a lightweight, high-performance automation tool written in C++ for Windows. It allows users to automate mouse clicks and keyboard presses with configurable timing and randomization to simulate human behavior.

## ?? Features

- **Mouse Automation**: Toggle automatic mouse clicking.
- **Keyboard Support**: Automate specific key presses alongside or instead of mouse clicks.
- **Configurable Intervals**: Set precise base delays between actions.
- **Humanized Variance**: Add randomization (variance) to delays to avoid detection or repetitive patterns.
- **Profile System**: Save and load multiple configuration profiles for different tasks or games.
- **Hotkeys**: Start and stop the automation engine with global shortcuts.

## ?? Getting Started

### Prerequisites

- Windows 10 or 11
- Visual Studio 2019/2022 (with C++ Desktop Development workload)

### Building from Source

1. Clone the repository:
   ```bash
   git clone https://github.com/yourusername/mega-clicker.git
   ```
2. Open `Mega Clicker.slnx` (or `.sln`) in Visual Studio.
3. Select the build configuration (Debug/Release, x64).
4. Build the solution (`Ctrl+Shift+B`).

## ?? Usage

1. Launch `Mega Clicker.exe`.
2. **Configure Settings**:
   - Enable **Mouse** or **Keyboard** automation.
   - For keyboard, specify the character to press.
   - Adjust the **Delay** (seconds) and **Variance** (± seconds).
3. **Manage Profiles**:
   - Save your current setup as a named profile.
   - Load existing profiles from the dropdown.
4. **Run**:
   - Click **Start** to begin automation.
   - Click **Stop** to halt.
   - (Optional) Use configured hotkeys (Start/Stop/Toggle) if available.

## ??? Architecture

- **Core Engine**: `ClickerEngine` manages a dedicated worker thread for precise timing and execution.
- **UI**: Windows API (Win32) based interface for low overhead.
- **Config**: Settings are serialized and managed via `ProfileManager`.

## ?? Contributing

Contributions are welcome! Please feel free to submit a Pull Request.

## ?? License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
