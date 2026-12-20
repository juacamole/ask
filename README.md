# ask

tiny CLI chat for local models managed by [allam](https://github.com/juacamole/allam). Streams answers from `llama-server` in router mode.

## features

- uses the loaded model, or offers a menu to load one via `allam load`
- thinking in italic gray, sent back with the history so the model keeps its plan
- framed, colored code blocks and highlighted `inline code`
- tokens/s, new and cached prompt tokens, and context usage after every reply
- reasoning effort per chat, levels read from the model's chat template
- readline prompt: history, Ctrl-L, Shift+Enter for a new line (kitty; tmux needs `extended-keys on`)

Tech stack: C++20, cpp-httplib, nlohmann/json, readline, CMake, Nix.

## usage

```sh
nix run github:juacamole/ask    # or: direnv allow && cmake -B build && cmake --build build
```

```sh
/model             # switch or load a model, clears the history
/effort [level]    # menu of the template's levels, or any value: /effort 0.5
/clear             # new conversation
/exit              # also Ctrl-D, or Ctrl-C at the prompt
```

Ctrl-C stops a reply. Shift+Enter, Ctrl-J or Alt+Enter insert a newline.

Server: `http://127.0.0.1:8080` (override with `ASK_URL`). Needs `allam` on `PATH`.
