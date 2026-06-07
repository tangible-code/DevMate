const fileContents = {
    "index.html": `<!DOCTYPE html>
<html>
<head>
  <title>My Project</title>
</head>
<body>
  <h1>Hello World</h1>
</body>
</html>`,
    "styles.css": `body {
  background-color: #f0f0f0;
  color: #333;
}`,
    "script.js": `document.addEventListener("DOMContentLoaded", () => {
  console.log("Hello from JS!");
});`,
    "logo.png": "[binary file – preview unavailable]"
  };

  // Collapsible folders
  document.querySelectorAll('.folder').forEach(folder => {
    folder.addEventListener('click', function (e) {
      e.stopPropagation();
      this.classList.toggle('open');
    });
  });

  // File click handler
  const files = document.querySelectorAll(".file");
  const codeOutput = document.getElementById("code-output");

  files.forEach(file => {
    file.addEventListener("click", function (e) {
      e.stopPropagation();
      const fileName = file.getAttribute("data-file");
      const lang = file.getAttribute("data-lang") || "markup";
      const content = fileContents[fileName] || "File not found.";

      codeOutput.className = `language-${lang}`;
      codeOutput.textContent = content;
      Prism.highlightElement(codeOutput);
    });
  });