const source = document.querySelector("#source");
const sourceLabel = document.querySelector('label[for="source"]');
const run = document.querySelector("#run");
const status = document.querySelector("#status");
const output = document.querySelector("#output");
const openDocs = document.querySelector("#open-docs");
const languageDocs = document.querySelector("#language-docs");

openDocs.addEventListener("click", () => languageDocs.showModal());

const editor = window.CodeMirror?.fromTextArea(source, { lineNumbers: true });
if (editor) {
    const input = editor.getInputField();
    input.id = "source-editor";
    input.spellcheck = source.spellcheck;
    if (sourceLabel) {
        sourceLabel.htmlFor = input.id;
    }
}

function isDevUiMode() {
    const params = new URLSearchParams(window.location.search);
    const forceSkip = params.get("skipWasm") === "1" || params.get("dev") === "1";

    // Use only one condition if you want WASM to load normally on localhost
    return forceSkip;
}

function appendOutput(line) {
    output.append(line + "\n");
}

function bindUiWithoutWasm() {
    run.addEventListener("click", () => {
        output.textContent = "";
        appendOutput("[Dev UI mode] WASM execution skipped.");
        status.textContent = "Dev UI mode (WASM disabled).";
    });

    status.textContent = "Dev UI mode (WASM not loaded).";
    run.disabled = false;
}

async function initialize() {
    if (isDevUiMode()) {
        bindUiWithoutWasm();
        return;
    }

    try {
        const dumblang = await createDumblang({
            print: appendOutput,
            printErr: appendOutput,
        });

        run.addEventListener("click", () => {
            output.textContent = "";
            try {
                const result = dumblang.ccall(
                    "RunDumblangScript", "number", ["string"], [editor?.getValue() ?? source.value],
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
