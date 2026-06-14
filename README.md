# Mini JavaScript Engine in C++

This project is a lightweight JavaScript interpreter written in C++. It reads JavaScript code, parses it, and executes it using a custom lexer, parser, AST interpreter, runtime values, environments, and built-in functions.

## Features

- Variable declarations with `let` and `const`
- Primitive values: numbers, strings, booleans, `null`, and `undefined`
- Arrays, objects, and functions
- Arithmetic, comparison, logical, and assignment operators
- `if`, `else if`, `else`, and `switch`
- `for`, `while`, and `do...while` loops
- Function declarations, function expressions, arrow functions, callbacks, rest parameters
- Spread syntax for arrays, objects, and function calls
- Common array methods: `push`, `pop`, `shift`, `unshift`, `slice`, `splice`, `concat`, `includes`, `indexOf`, `sort`, `reverse`, `map`, `filter`, `reduce`, `find`, `some`, `every`
- Common string methods: `replace`, `replaceAll`, `substring`, `slice`, `split`, `trim`, `toUpperCase`, `toLowerCase`, `includes`, `startsWith`, `endsWith`, `indexOf`
- `Math` object methods such as `floor`, `ceil`, `round`, `abs`, `sqrt`, `pow`, `min`, `max`, `random`, and `trunc`
- Basic `Date` object support
- Basic type conversion using `String`, `Number`, and `Boolean`

## Requirements

- A C++ compiler such as `g++`
- Windows PowerShell, Command Prompt, or any terminal

## Build

From the project directory, run:

```powershell
g++ main.cpp -std=c++17 -o jsengine.exe
```

If you already have `jsengine.exe` in the folder, you can run it directly without rebuilding.

## Run JavaScript From a File

Create a JavaScript file, for example `demo.js`:

```js
let name = "Hackathon";
console.log("Hello " + name);

let arr = [1, 2, 3, 4];
console.log(arr.map(x => x * 2).join(","));
```

Run it with:

```powershell
.\jsengine.exe demo.js
```

Expected output:

```text
Hello Hackathon
2,4,6,8
```

You can also run the included test files:

```powershell
.\jsengine.exe test1.js
.\jsengine.exe test2.js
.\jsengine.exe test3.js
.\jsengine.exe test4.js
.\jsengine.exe test5.js
```

## Interactive REPL Mode

If you run the engine without a file name, it starts an interactive REPL:

```powershell
.\jsengine.exe
```

Example:

```text
Mini JS Engine REPL
Type JavaScript code, or type exit to quit.
js> let x = 5;
js> x += 7;
js> console.log(x);
12
js> exit
```

Use `console.log(...)` to print values. Typing an expression like `x;` will evaluate it, but the REPL does not automatically print expression results.

## Example Programs

### Conditionals

```js
let num = 7;

if (num % 2 === 0) {
    console.log(num + " is Even");
} else {
    console.log(num + " is Odd");
}
```

### Functions and Arrays

```js
function square(x) {
    return x * x;
}

let nums = [1, 2, 3, 4];
let squares = nums.map(x => square(x));

console.log(squares.join(","));
```

### Objects and Spread

```js
let user = { name: "Asha", score: 10 };
let updated = { ...user, score: user.score + 5 };

console.log(updated.name);
console.log(updated.score);
```

## Project Structure

- `main.cpp` - program entry point, file runner, and REPL mode
- `lexer.h` - tokenizes JavaScript source code
- `parser.h` - parses tokens into an AST
- `interpreter.h` - evaluates AST nodes
- `val.h` - runtime value representation and type conversion
- `env.h` - variable environment and scope handling
- `builtins.h` - built-in objects and methods such as `console`, `Math`, `Date`, arrays, and strings
- `test1.js` to `test5.js` - sample JavaScript programs

## Notes

This engine supports a practical subset of JavaScript for learning and demonstration. It is not a complete ECMAScript implementation like Node.js or a browser JavaScript engine.

For hackathon judging, the recommended usage is file-based execution:

```powershell
.\jsengine.exe input.js
```
