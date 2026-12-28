# CLI Arguments

The Cxy standard library provides a powerful and modern command-line argument parser through `stdlib/args.cxy`. This library is designed to make building CLI applications as easy and intuitive as possible, following patterns established by popular tools like Docker, Git, and kubectl.

## Overview

The args library takes a hierarchical approach to command structure, where your application can have multiple subcommands, each with their own flags and further subcommands. This creates a tree-like structure that's both powerful for complex applications and simple for basic use cases.

When you create a CLI application with this library, you get automatic help generation, type-safe flag parsing, and a clean separation between argument parsing and command execution. The library handles all the tedious work of parsing different flag formats, validating inputs, and generating helpful error messages.

## Getting Started

The simplest way to create a CLI application is to use the `RootCommand` factory function, which automatically sets up help flags and a help command for you:

```cxy
import "stdlib/args.cxy" as args

func main(argv: [string]): i32 {
    var cli = args.RootCommand("myapp", "My awesome application")
    
    var (finalCmd, shouldExecute) = cli.parse(argv) catch (null, false)
    if shouldExecute && finalCmd {
        return finalCmd.execute()
    }
    return 0
}
```

This creates a basic CLI that responds to `myapp --help` and `myapp help` commands automatically. The `parse` method returns two values: the final command that should be executed, and a boolean indicating whether execution should proceed (it returns false when help is requested).

## Understanding Commands

Commands are the building blocks of your CLI application. Every CLI starts with a root command, which can contain subcommands, and those subcommands can contain their own subcommands. This creates a hierarchy like `myapp server start` or `git branch create feature-xyz`.

Each command can have its own flags (options that modify behavior), its own action (code that runs when the command is invoked), and its own set of valid arguments. Commands also inherit flags from their parent commands, making it easy to have global options that apply everywhere.

Creating subcommands is straightforward:

```cxy
var serverCmd = args.Command("server", "Manage the application server")
serverCmd.setAction((cmd: &args.Command) => {
    println("Server management selected")
    return 0
})
cli.addCommand(serverCmd)
```

The action is a lambda function that receives the command object and returns an exit code. Inside this function, you can access all the parsed flags and arguments to implement your command's behavior.

Each subcommand links back to its parent via `Command.parent: @weak This`, preventing strong reference cycles in command trees. Call `cmd.parent.upgrade()` whenever you need to inspect or traverse parent commands.

## Working with Flags

Flags (also called options) are how users customize the behavior of your commands. The args library supports boolean flags, string flags, integer flags, repeatable list flags, key-value map flags, and interactive/secret flags.

Boolean flags can be specified in multiple ways. When you create a flag like `args.Flag("verbose", 'v', "Enable verbose output", false)`, users can activate it with `--verbose`, `-v`, `--verbose=true`, or combine multiple short flags like `-vd` for both verbose and debug.

String and integer flags require values and support standard Unix conventions: `--config=file.json`, `--config file.json`, `-c file.json`, and attached short-flag values such as `-O3`, `-DFOO`, `-j4`, or `-c=file.json` (any remainder after a non-boolean short flag is consumed as its value). The library validates input types automatically.

### Repeatable (List) Flags

Flags that can appear multiple times to build a collection of values are created using `Flag.list`:

```cxy
var includeFlag = args.Flag.list("include", "Directories to search")
cmd.addFlag(includeFlag)
```

Users can pass `--include dir1 --include=dir2`. In your action handler, access the values using:

```cxy
var dirs = cmd.flagValues.getList("include")
var count = cmd.flagValues.count("include")
```

### Map Flags

Flags that accept key-value pairs using colon syntax (`--name:key value` or `--name:key=value`) are created with `Flag.map`:

```cxy
var tagFlag = args.Flag.map("tag", "Build metadata tags")
cmd.addFlag(tagFlag)
```

Users can pass `--tag:env production --tag:region=us-west-2`. In your handler:

```cxy
var tags = cmd.flagValues.getMap("tag")
if tags {
    var env = (*tags).["env"]
}
```

### Secret Flags

Values like passwords, API keys, and sensitive tokens should never be passed as command-line arguments to prevent leaks in shell history and process inspection (`ps`). Use `Flag.secret`:

```cxy
// Optional shorthand, environment variable fallback, and confirmation prompt
var passFlag = args.Flag.secret("password", 'p', "Database password", "DB_PASSWORD".s, confirm: true)
cmd.addFlag(passFlag)
```

**Secret flag behavior:**
- **Command-line rejection**: Passing `--password hunter2` or `-p hunter2` is rejected as a usage `ParseError`. Passing bare `--password` triggers interactive entry.
- **Resolution precedence**:
  1. The flag's bound environment variable (e.g. `DB_PASSWORD`).
  2. An interactive prompt without terminal echo when stdin is a terminal (`isatty`).
  3. A single line from `stdin` when input is piped or running in CI (`!isatty`).
- **Confirmation**: When `confirm: true` is set, the prompt asks twice and rejects mismatches with a `ValidationError`.
- **Terminal safety**: Prompts are written to `/dev/tty` or `stderr` (never polluting `stdout`), terminal echo suppression is signal-safe (restoring terminal state on normal exit, `Ctrl-C`, `Ctrl-D`, or `SIGTERM`), and a trailing newline is emitted after masked input.

### Prompt Flags

For inputs users prefer not to type every run (like usernames), use `Flag.prompt`:

```cxy
var userFlag = args.Flag.prompt("username", 'u', "Username", defaultValue: "admin".s, envVar: "APP_USER".s)
cmd.addFlag(userFlag)
```

If the flag is omitted from the command line and environment, the CLI prompts with normal echo showing the default: `username [admin]: `. Pressing Enter accepts the default value. When piped or in CI, it reads one line from `stdin`.

### Environment Variable Binding

When you supply an environment variable name, the library uses it as a fallback if the flag is omitted from the command line:

```cxy
var tokenFlag = args.Flag("token", 't', "API token", "".s, "API_TOKEN")
cmd.addFlag(tokenFlag)
```

### Terminal Flags

Terminal flags (like `--help` and `--version`) short-circuit command execution, positional argument validation, and required flag checks. When a terminal flag is encountered, `parse()` returns `(finalCmd, false)` so your application can display information without failing on missing inputs:

```cxy
cmd.addVersionFlag("1.2.0".s)
```

## Flag Inheritance and Scope

The library distinguishes between local flags (available only to a specific command) and persistent flags (inherited by all subcommands across the entire hierarchy).

Local flags are added with `addFlag` and only apply to that specific command. Persistent flags are added with `addPersistentFlag` and propagate recursively down to children, grandchildren, and all descendant commands.

Persistent flags can be declared on the root command or intermediate commands, and they propagate regardless of whether subcommands are registered before or after `addPersistentFlag`. Users can place persistent flags anywhere on the command line:

```sh
# All of these invocations inherit --json:
mycli --json user list
mycli user --json list
mycli user list --json
```

When you use the `RootCommand` factory, it automatically adds persistent `--help` and `-h` flags, which is why every command in your application automatically supports help without any extra work.

## Positional Arguments and Validation

Commands can declare expected positional arguments with `addArg` using `PositionalArg`. The library automatically validates required arguments, checks argument counts, and fills in optional defaults.

```cxy
var copyCmd = args.Command("cp", "Copy source to destination")

// Required argument
copyCmd.addArg(args.PositionalArg("source", "Source file to copy"))

// Optional argument with default value
copyCmd.addArg(args.PositionalArg("destination", "Destination path", ".".s))

// Variadic trailing argument (captures one or more trailing words)
// args.PositionalArg("files", "Additional files", required: false, variadic: true)
```

### Argument Validation Rules

- **Missing required arguments**: If a user omits a required positional argument, parsing fails with `ValidationError: missing required argument: <name>`.
- **Too many arguments**: If more arguments are provided than declared (and the command is not variadic), parsing fails with `ValidationError: too many arguments: expected at most <N>, got <M>`.
- **Optional defaults**: When an optional argument is omitted, its configured default value is automatically populated into `cmd.args`.

### Subcommand vs. Positional Argument Resolution

When a command defines subcommands (e.g. `api-cli user` and `api-cli status`):
- If the command **does not** declare positional arguments, any unrecognized word is treated as an invalid subcommand and immediately fails:
  ```
  ParseError: unknown command 'nonsense' for 'api-cli'
  ```
  This prevents mistyped subcommands from silently falling through to execute a root action.
- If a root command defines both subcommands and its own root `action`, invoking `api-cli` without arguments runs the root action, while `api-cli user` routes to the subcommand. Passing unrecognized words like `api-cli statuss` correctly reports an unknown command error.

## Flag Groups and Validation

For more complex scenarios, the library supports flag groups that enforce relationships between flags. You might have mutually exclusive flags where only one can be specified, or flags that must be provided together.

Mutually exclusive groups are useful for output formatting options where you want either JSON or YAML, but not both:

```cxy
var formatGroup = args.FlagGroup("format", args.FlagGroupType.MutuallyExclusive)
formatGroup.flags.push("json")
formatGroup.flags.push("yaml")
cmd.addFlagGroup(formatGroup)
```

Required together groups ensure that related flags are provided as a set, like username and password for authentication.

## Help System

One of the library's strongest features is its automatic help generation. Every command gets properly formatted help output that includes usage information, available subcommands, and all flags with their descriptions. The help system uses dynamic padding to ensure everything aligns nicely regardless of command or flag name length.

The help system works in multiple ways. Users can use `--help` or `-h` on any command, or they can use the dedicated help command with specific targets like `myapp help server start`. This flexibility matches what users expect from modern CLI tools.

When a command has no action defined, executing it automatically shows help instead of failing. This makes exploration intuitive - users can type partial commands to see what's available.

## Shell Completion

`Command` can generate completion scripts for **bash**, **zsh**, and **fish** directly from your registered subcommands, flags, and positional arguments.

The easiest way to expose completions is `Command.addCompletionCommand(useRoot: bool = false): !void`, which adds a `completion <shell>` subcommand that prints the script to `stdout`:

```cxy
var cli = args.RootCommand("myapp", "My awesome application")
// ... register subcommands and flags ...
cli.addCompletionCommand()
```

Users can then enable completions with:

```sh
source <(myapp completion bash)
source <(myapp completion zsh)
myapp completion fish | source
```

When adding `completion` to a nested or detached command group, pass `addCompletionCommand(true)` so it walks up `Command.parent` (`@weak This`) to emit completions for the top-level root binary.

You can also render scripts programmatically with:
- `cmd.generateCompletion(shell: strview, os: &OutputStream, progName: strview = "".s): !void` (`"bash"`, `"zsh"`, or `"fish"`; raises `ParseError` for unknown shells)
- `cmd.generateBashCompletion(os: &OutputStream, progName: strview = "".s): void`
- `cmd.generateZshCompletion(os: &OutputStream, progName: strview = "".s): void`
- `cmd.generateFishCompletion(os: &OutputStream, progName: strview = "".s): void`

## Practical Example

Here's a more complete example showing how these concepts work together:

```cxy
func main(argv: [string]): i32 {
    var docker = args.RootCommand("docker", "Container management platform")
    
    // Global configuration that all commands inherit
    docker.addPersistentFlag(args.Flag("config", 'c', "Configuration directory", "~/.docker".s))
    docker.addPersistentFlag(args.Flag("debug", 'd', "Enable debug output", false))
    
    // Container management subcommand
    var container = args.Command("container", "Manage containers")
    
    // Run command with specific flags
    var run = args.Command("run", "Create and run a new container")
    run.addFlag(args.Flag("detach", 'd', "Run in background", false))
    run.addFlag(args.Flag("name", 'n', "Container name", "".s))
    run.addFlag(args.Flag("port", 'p', "Port mapping", "".s))
    
    run.setAction((cmd: &args.Command) => {
        // Access the image name from positional arguments
        if cmd.args.empty() {
            stderr << "Error: image name required\n"
            return 1
        }
        
        var image = cmd.args.[0]
        var detached = cmd.flagValues.getBool("detach")
        var name = cmd.flagValues.getString("name")
        
        println("Running container from image: ", image)
        if detached {
            println("Running in background mode")
        }
        if !name.empty() {
            println("Container name: ", name)
        }
        
        return 0
    })
    
    container.addCommand(run)
    docker.addCommand(container)
    
    // Parse and execute
    var (finalCmd, shouldExecute) = docker.parse(argv) catch (null, false)
    
    if !finalCmd {
        stderr << "Failed to parse arguments\n"
        return 1
    }
    
    if !shouldExecute {
        // Help was shown, exit successfully
        return 0
    }
    
    return finalCmd.execute()
}
```

This creates a CLI that supports commands like `docker container run --detach --name web nginx`, with automatic help available at every level.

## Accessing Parsed Values

Once parsing is complete, you access flag values through the command's `flagValues` object using type-specific methods:

```cxy
// Scalar flags
var verbose = cmd.flagValues.getBool("verbose")
var port = cmd.flagValues.getInt("port")
var config = cmd.flagValues.getString("config")

// Repeated (list) flags
var includes = cmd.flagValues.getList("include")   // Vector[strview]
var count = cmd.flagValues.count("include")

// Key-value map flags
var tags = cmd.flagValues.getMap("tag")            // HashMap[strview, strview]

// Check presence
var hasPort = cmd.flagValues.has("port")
```

Positional arguments are available through `cmd.args` (`Vector[strview]`). If positional arguments were declared with `addArg()`, optional arguments without user-supplied values will have their default values already populated in `cmd.args`.

The library ensures type safety throughout this process. If a user provides an invalid integer for an integer flag or an invalid value for a boolean flag, parsing fails with a clear error message.

## Future Enhancements

The following features are shipped or planned:

### Flag Types
- [x] **Repeatable flags (`Flag.list`)**: `--param p1 --param p2` support
- [x] **Key-value map flags (`Flag.map`)**: `--param:key value` support
- [x] **Secret flags (`Flag.secret`)**: Masked, no-echo prompts with env fallback
- [x] **Interactive prompt flags (`Flag.prompt`)**: Prompt with default display
- [ ] **FloatFlag**: `--ratio 1.5` support

### Command Features  
- [x] **Root commands with actions**: Run default action when no subcommand is specified
- [x] **Strict subcommand validation**: Rejects unknown subcommands on parent commands
- [ ] **Command aliases**: `ls`, `list`, `ps` for same command
- [ ] **Hidden commands**: Commands not shown in help
- [ ] **Command suggestions**: "Did you mean 'start'?" for typos

### Validation
- [x] **Positional argument validation**: Required checks, count enforcement, defaults, variadics
- [x] **Password confirmation**: Double-entry verification (`confirm: true`)
- [x] **Mutually exclusive flag groups**: `FlagGroup.mutuallyExclusive`
- [ ] **Custom validators**: User-defined validation functions
- [ ] **Flag validation**: Port ranges, file existence, etc.

### Configuration
- [x] **Environment variable binding**: Automatic fallback from `envVar`
- [ ] **Config file integration**: JSON/YAML config file support
- [ ] **Precedence**: CLI > ENV > config file > defaults

### Advanced Help
- [x] **Automatic help generation**: Aligned formatting with usage, subcommands, and flags
- [x] **Persistent `--help` and `--version`**: Short-circuits validation
- [ ] **Examples section**: Show usage examples in help

### Shell Integration
- [x] **Shell completion**: Bash, zsh, and fish completion generation (`Command.addCompletionCommand`)
- [ ] **Colored output**: Terminal color support

Despite these future plans, the current library provides everything needed to build sophisticated command-line applications with clean, maintainable code.