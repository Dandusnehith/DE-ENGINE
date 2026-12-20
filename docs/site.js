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

// Progressive enhancement: all projects remain available without JavaScript.
const templateTools = document.querySelector(".template-tools");
if (templateTools) {
  const search = document.getElementById("template-search");
  const genre = document.getElementById("template-genre");
  const count = document.getElementById("template-count");
  const empty = document.getElementById("template-empty");
  const normalize = value => value.toLocaleLowerCase("en").trim().replace(/\s+/g, " ");
  const templates = Array.from(document.querySelectorAll("#template-list article"), card => ({
    card,
    genre: card.querySelector(".genre").textContent.trim(),
    text: normalize(Array.from(card.querySelectorAll("h3, p"), node => node.textContent).join(" "))
  }));
  for (const name of [...new Set(templates.map(template => template.genre))].sort()) {
    const option = document.createElement("option");
    option.value = name;
    option.textContent = name;
    genre.append(option);
  }
  function filterTemplates() {
    const words = normalize(search.value).split(" ").filter(Boolean);
    let visible = 0;
    for (const template of templates) {
      const matches = (!genre.value || template.genre === genre.value)
        && words.every(word => template.text.includes(word));
      template.card.hidden = !matches;
      if (matches) visible++;
    }
    count.textContent = `${visible} of ${templates.length} templates`;
    empty.hidden = visible !== 0;
  }
  search.addEventListener("input", filterTemplates);
  genre.addEventListener("change", filterTemplates);
  templateTools.addEventListener("submit", event => event.preventDefault());
  templateTools.addEventListener("reset", event => {
    event.preventDefault();
    search.value = "";
    genre.value = "";
    filterTemplates();
    search.focus();
  });
  filterTemplates();
  templateTools.hidden = false;
}
