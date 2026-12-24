// Opens the entry of the menu that is selected, to show its sections: that of
// the present page and those that are clicked. By default, Doxygen only does it
// for the main page, and the others need a click on the arrow.
(() => {
    const open = () => {
        const entry = document.querySelector("#nav-tree #selected");
        const arrow = entry && entry.querySelector(".arrowhead.closed");
        if (!arrow)
            return;
        // Doxygen moves the focus to the menu: give it back
        const toggle = arrow.closest("a"), before = document.activeElement;
        toggle.addEventListener("focus", () => {
            toggle.blur();
            before.focus();
        }, {once: true});
        toggle.click();
    };
    // Only when another entry is selected, so that it can be closed by hand
    new MutationObserver(changes => {
        if (changes.some(change => change.target.id === "selected"))
            open();
    }).observe(document.getElementById("nav-tree"), {
        attributes: true, attributeFilter: ["id"], subtree: true
    });
    open();
})();
