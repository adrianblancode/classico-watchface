// The phone keeps a copy for the settings page. The watch has its own persistent copy.
var storageKey = 'classico.settings.v1';
var limits = { Logo: 2, Format: 2, HideWR: 1, HideButtons: 1, HideBattery: 1, HideIndicator: 1, Large: 3, Segments: 6, HideLeadingZero: 1,
  CaseColor: 63, PrintColor: 63, TrimColor: 63, LcdColor: 63, DigitColor: 63 };
// The existing Large key stores Small (0), XLarge (1), Large (2) or Medium (3).
var defaults = { Large: 3, PrintColor: 63, TrimColor: 63, LcdColor: 63 };

function normalize(input) {
  var result = {};
  Object.keys(limits).forEach(function(key) {
    var n = input && input[key];
    var fallback = defaults[key] || 0;
    result[key] = typeof n === 'number' && n >= 0 && n <= limits[key] && n === Math.floor(n) ? n : fallback;
  });
  // The retired badge field distinguishes the original Black & Gold preset.
  if (input && input.BadgeColor === 62 && result.CaseColor === 0 &&
      result.PrintColor === 62 && result.TrimColor === 57 &&
      result.LcdColor === 0 && result.DigitColor === 42) {
    result.DigitColor = 63;
  }
  if (result.DigitColor === result.LcdColor) {
    result.DigitColor = result.LcdColor ^ 63;
  }
  // Match the watch's migration of retired shades to Off, Light or Dark.
  result.Segments = [0, 4, 6, 6, 4, 4, 6][result.Segments];
  return result;
}

function readSettings() {
  try {
    return normalize(JSON.parse(localStorage.getItem(storageKey)));
  } catch (e) {
    return normalize(null);
  }
}

Pebble.addEventListener('configmessage', function(event) {
  var request = event.data || {};
  if (request.type === 'read') {
    event.respond({ settings: readSettings(), platform: Pebble.getActiveWatchInfo().platform });
  } else if (request.type === 'save' && request.settings) {
    var settings = normalize(request.settings);
    Pebble.sendAppMessage(settings, function() {
      localStorage.setItem(storageKey, JSON.stringify(settings));
      event.respond({ saved: true });
    }, function() {
      event.respond({ error: 'Start Classico on your watch and try again.' });
    });
  } else {
    event.respond({ error: 'Unknown request' });
  }
});
