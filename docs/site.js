const views = {
  scene: ["Scene editor", "Scene hierarchy, player sprite and inspector in the DE ENGINE workspace"],
  flow: ["DE Visual Flow", "Typed connections for movement and a grounded jump in Runner.dotGraph"],
  code: ["DE Code Studio", "Runner.lua open in the integrated Lua editor"],
  game: ["Play mode", "Sunfall Relay running inside the editor with movement controls and the score HUD"]
};
const screenImage = document.getElementById("screen");
const selector = document.querySelectorAll("[data-view]");
for (const button of selector) {
  button.addEventListener("click", () => {
    const key = button.dataset.view;
    const [caption, alt] = views[key];
    for (const other of selector) other.setAttribute("aria-pressed", String(button === other));
    screenImage.src = `screens/${key}.png`;
    screenImage.alt = alt;
    screenImage.parentElement.href = screenImage.src;
    document.getElementById("caption").textContent = `Sunfall Relay · ${caption}`;
  });
}
