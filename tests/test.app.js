/**
 * @file test.app.js
 * unit test for parts of app.js that don't need the remote to test.
 */

const{test} = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");
const {pathToFileURL} = require("node:url");

//fake web page for app.js to load
const elements = {};
function fakeElement() {
    return {
        value: "",
        textContent: "",
        childern: [],
        appendChild(child) {
            this.childern.push(child);
        },
        append() {},
    };
}

const page = vm.createContext({
    document: {
        getElementById: (id) => (elements[id] ??= fakeElement()),
        createElement: fakeElement,
    },
    fetch: async () => ({json: async() => []}),
});

const appFile = path.join(__dirname, "..", "app.js");
vm.runInContext(fs.readFileSync(appFile, "utf8"), page, {
    filename: pathToFileURL(appFile).href,
});

//Tests
test("log adds a message to the log box", () => {
    page.log("hello");
    assert.equal(elements.log.textContent, "hello\n");
});

test("handleLine puts the remote's keys in the dropdowns", () => {
    page.handleLine("button2=233,80");
    assert.equal(elements.button02.value, "233");
    assert.equal(elements.button12.value, "80");
});

test("handleLine logs OK and ERROR lines", () => {
    page.handleLine("OK");
    page.handleLine("ERROR unknown command");
    assert.ok(elements.log.textContent.includes("OK"));
    assert.ok(elements.log.textContent.includes("ERROR unknown command"));
});