/**
 * @file app.js
 * web page for changing what the remote's buttons do over usb
 * runs on index.html
 */

// parts of index.html that this file uses
const connectButton = document.getElementById("connect");
const loadButton = document.getElementById("load");
const saveButton = document.getElementById("save");
const testButton = document.getElementById("test");
const buttons = document.getElementById("buttons");
const logBox = document.getElementById("log");
const buttonNames = [
    "Play/Pause",
    "Skip Forward",
    "Skip Backward",
    "Volume Up",
    "Volume Down",
];

let port; ///< the usb port
let writer; ///< sends text to the remote

/** put messages in the log box.
 * @param message the message to log
 */
function log(message) {
    logBox.textContent += message + "\n";
}

/** make a dropdown menu for the keys
 * @param id the id for the dropdown
 * @param keys the list of keys to include in the dropdown
 * @returns the created dropdown element
 */
function buttonDropdown(id, keys) {
    const dropdown = document.createElement("select");
    dropdown.id = id;

    for (const key of keys) {
        const name = key[1].content; // the name of the key, such as "MEDIA_PLAY_PAUSE"
        const hex = key[2].content; // the hex value of the key, such as "0xCD"

        if (name.startsWith("KEY_MOD_")) continue; // keys such as shift, ctrl, and alt are not supported by the remote

        const option = document.createElement("option");
        option.value = parseInt(hex, 16); // hex value of the key becomes a number
        option.textContent = name;
        dropdown.appendChild(option);
    }
    return dropdown;
}

/** load the key lists and make a row of dropdowns for each button. */
async function ButtonRows() {
    const mediaResponse = await fetch("mediakeynames.json");
    const mediaKeys = await mediaResponse.json();
    const keyboardResponse = await fetch("keynames.json");
    const keyboardKeys = await keyboardResponse.json();

    for (let i = 1; i <= 5; i++) {
        const row = document.createElement("p");
        // add a row for each button with media and keyboard dropdowns
        row.append(
            buttonNames[i - 1] + ": media ",
            buttonDropdown("button0" + i, mediaKeys),
            " keyboard ",
            buttonDropdown("button1" + i, keyboardKeys),
        );

        buttons.appendChild(row);
    }
}

ButtonRows(); // create the button rows for the dropdown menu

/** open the usb port to the remote */
async function connect() {
    port = await navigator.serial.requestPort(); // request a port from the user
    await port.open({ baudRate: 115200 }); // open the serial port

    // turns text into bytes for sending over usb
    const encoder = new TextEncoderStream();
    encoder.readable.pipeTo(port.writable);
    writer = encoder.writable.getWriter();

    connectButton.disabled = true;
    loadButton.disabled = false;
    saveButton.disabled = false;
    log("Connected to the remote");

    readLines();
}

/** read text from the remote and split it into lines */
async function readLines() {
    const decoder = new TextDecoderStream();
    port.readable.pipeTo(decoder.writable);
    const reader = decoder.readable.getReader();

    let leftover = ""; // leftover text that hasn't fully arrived yet
    while (true) {
        const { value, done } = await reader.read();
        if (done) break;

        leftover += value;
        const lines = leftover.split("\n");
        leftover = lines.pop(); // the last line may not be complete yet

        for (const line of lines) {
            handleLine(line.trim());
        }
    }
}

/** fill in the dropdowns from one line received from the remote
 * @param line the line received from the remote
 */
function handleLine(line) {
    // remote answers with button1 = to button5= lines, then OK
    if (line.startsWith("button")) {
        const number = line.charAt(6); // the number of the button, such as "1" for button1
        const values = line.substring(8).split(","); // gives values such as ["205", "40"]
        document.getElementById("button0" + number).value = values[0];
        document.getElementById("button1" + number).value = values[1];
        log(line);
    } else if (line == "OK" || line.startsWith("ERROR")) {
        // log OK or ERROR lines
        log(line);
    }
}

/** ask the remote for its settings  */
async function load() {
    await writer.write("GET\n");
    log("asked the remote to send its settings");
}

/** send every dropdown's value to the remote */
async function save() {
    const dropdowns = buttons.querySelectorAll("select");
    for (const dropdown of dropdowns) {
        // sends lines like "SET button01 205" to the remote
        await writer.write("SET " + dropdown.id + " " + dropdown.value + "\n");
    }
    log("sent the settings to the remote");
}
