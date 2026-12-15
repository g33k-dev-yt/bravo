/* Bravo website - tiny progressive enhancement. No cookies, no tracking, no network calls.
   Everything on the site is readable with JavaScript turned off. */
(function () {
  "use strict";

  // Copy buttons on code blocks (W8). The language label and the code are
  // plain HTML; only the copy action needs script.
  var copies = document.querySelectorAll("[data-copy]");
  Array.prototype.forEach.call(copies, function (btn) {
    btn.addEventListener("click", function () {
      var block = btn.closest(".codeblock");
      var pre = block && block.querySelector("pre");
      if (!pre) return;
      var text = pre.innerText;
      function done(ok) {
        btn.textContent = ok ? "Copied" : "Copy failed";
        window.setTimeout(function () { btn.textContent = "Copy"; }, 1600);
      }
      if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(text).then(function () { done(true); }, function () { done(false); });
      } else {
        done(false);
      }
    });
  });

  // Storage notice (W13-adjacent, honest): the site sets no cookies. The
  // choice is remembered in this browser only.
  var KEY = "bravo-consent";
  try {
    var banner = document.getElementById("consent");
    if (banner && !window.localStorage.getItem(KEY)) banner.hidden = false;
    var choices = document.querySelectorAll("[data-consent]");
    Array.prototype.forEach.call(choices, function (b) {
      b.addEventListener("click", function () {
        try { window.localStorage.setItem(KEY, b.getAttribute("data-consent")); } catch (e) {}
        if (banner) banner.hidden = true;
      });
    });
  } catch (e) { /* private mode: the notice simply stays visible */ }
})();
