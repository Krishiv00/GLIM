module.exports = {
  siteUrl: "https://krishiv00.github.io/GLIM/",
  repo: "https://github.com/Krishiv00/GLIM",

  repoBranch: "main",

  // used as the home page
  home: "introduction",

  sections: [
    { title: "Guide", pages: [["introduction", "Introduction"], "installation", "first-window", "concepts"] },
    { title: "Copy-paste boilerplate", pages: [["bp-window", "Empty window"], ["bp-2d", "2D triangle"], ["bp-3d", "3D scene with a cube"], ["bp-cloth", "Cloth simulation"]] },
    { title: "System", pages: ["window", "events", "input", "math", "time", "shapes"] },
    { title: "Graphics", pages: ["shader", "vertex-array", "cameras", "textures", "font", "text", "models", "render-target", "ssbo-compute"] },
    { title: "Extras", pages: ["audio", "widgets"] },
    { title: "Going further", pages: ["raw-opengl", "recipes", "from-sfml", "troubleshooting"] }
  ]
};
