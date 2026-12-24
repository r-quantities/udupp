// Opens the entry of the present page in the menu, to show its sections. By
// default, Doxygen does it only for the main page.
(() => {
    const open = () => {
        const entry = document.querySelector("#nav-tree #selected");
        if (!entry)
            return false;
        const arrow = entry.querySelector(".arrowhead.closed");
        if (arrow) {
            // Doxygen moves the focus to the menu: give it back
            const toggle = arrow.closest("a"), before = document.activeElement;
            toggle.addEventListener("focus", () => {
                toggle.blur();
                before.focus();
            }, {once: true});
            toggle.click();
        }
        return true;
    };
    // The menu is built after the page is loaded
    const observer = new MutationObserver(() => {
        if (open())
            observer.disconnect();
    });
    if (!open())
        observer.observe(document.getElementById("nav-tree"), {
            attributes: true, attributeFilter: ["id"],
            childList: true, subtree: true
        });
})();
