const source = document.querySelector("#source");
const run = document.querySelector("#run");
const status = document.querySelector("#status");
const output = document.querySelector("#output");

function appendOutput(line) {
    output.append(line + "\n");
}

async function initialize() {
    try {
        const dumblang = await createDumblang({
            print: appendOutput,
            printErr: appendOutput,
        });

        run.addEventListener("click", () => {
            output.textContent = "";
            try {
                const result = dumblang.ccall(
                    "RunDumblangScript", "number", ["string"], [source.value],
                );
                status.textContent = result === 0 ? "Finished." : "Program failed.";
            } catch (error) {
                appendOutput(String(error));
                status.textContent = "Execution failed.";
            }
        });

        status.textContent = "Ready.";
        run.disabled = false;
    } catch (error) {
        appendOutput(String(error));
        status.textContent = "Could not load WebAssembly.";
    }
}

initialize();
