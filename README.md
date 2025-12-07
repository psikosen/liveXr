# LiveXr - ArXiv Paper Tracker

A real-time ArXiv paper tracking application built with Dear ImGui. Features a dual-panel interface for browsing papers with AI-powered summaries via Ollama integration.

![LiveXr Screenshot](docs/screenshot.png)

## Features

- **📡 Live ArXiv Feed**: Track papers across multiple categories with tabbed interface
- **🔄 Auto-Refresh**: Papers automatically update every hour
- **⌨️ Manual Refresh**: Press Enter to refresh the current topic instantly
- **🤖 AI Summaries**: Generate paper summaries using Ollama (local LLM)
- **📄 Dual Panel View**: 
  - Left: Live paper feed with topic tabs
  - Right: Detailed paper view with abstract and AI summary
- **🌐 Quick Access**: One-click to open papers on web or download PDF
- **🔍 Search**: Search across all ArXiv papers

## Prerequisites

- macOS (tested on 12+)
- CMake 3.16+
- GLFW 3.3+
- curl
- Ollama (optional, for AI summaries)

## Installation

### Quick Install

```bash
./build.sh
```

### Manual Install

1. Install dependencies:
```bash
brew install cmake glfw curl
```

2. Build the project:
```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(sysctl -n hw.ncpu)
```

3. Run:
```bash
./LiveXr
```

## Usage

### Keyboard Shortcuts

| Key | Action |
|-----|--------|
| `Enter` | Refresh current topic |
| `Ctrl+R` | Refresh all topics |
| `Cmd+F` | Open search |
| `Cmd+Q` | Quit |

### Topic Tabs

The left panel shows papers organized by ArXiv category:
- **Machine Learning** (cs.LG)
- **Computer Vision** (cs.CV)
- **NLP** (cs.CL)
- **AI General** (cs.AI)
- **Robotics** (cs.RO)
- And more...

### Paper Details

Click on any paper to see:
- Full title and authors
- Complete abstract
- AI-generated summary (requires Ollama)
- Quick links to web page and PDF

### Ollama Integration

For AI summaries, install and run Ollama:

```bash
# Install Ollama
curl -fsSL https://ollama.com/install.sh | sh

# Pull a model
ollama pull llama3.2

# Start Ollama server
ollama serve
```

The app will automatically detect Ollama and enable the "Generate Summary" button.

## Configuration

Edit `config.json` to customize:

```json
{
    "ollama": {
        "host": "localhost",
        "port": 11434,
        "model": "llama3.2"
    },
    "arxiv": {
        "max_papers_per_topic": 50,
        "refresh_interval_minutes": 60
    }
}
```

## Project Structure

```
liveXr/
├── CMakeLists.txt          # Build configuration
├── build.sh                # Quick build script
├── config.json             # App configuration
├── README.md
└── src/
    ├── main.cpp            # Entry point & ImGui setup
    ├── app_state.h/cpp     # Application state management
    ├── arxiv_client.h/cpp  # ArXiv API client
    ├── ollama_client.h/cpp # Ollama integration
    ├── paper.h             # Data structures
    └── ui_components.h/cpp # ImGui UI components
```

## Dependencies

- [Dear ImGui](https://github.com/ocornut/imgui) - Immediate mode GUI
- [GLFW](https://www.glfw.org/) - Window/input handling
- [curl](https://curl.se/) - HTTP requests
- [pugixml](https://pugixml.org/) - XML parsing (ArXiv Atom feeds)
- [nlohmann/json](https://github.com/nlohmann/json) - JSON parsing

## License

MIT License - See LICENSE file for details.

## Acknowledgments

- ArXiv for providing the open API
- Dear ImGui for the excellent GUI library
- Ollama for local LLM inference
