// PebbleKit JS: passes the Clay settings on to the watch.
var Clay = require('@rebble/clay');
var clayConfig = require('./config');

// Runs inside the config page (ES5 only): show the custom colours only when
// the theme "Custom" is selected.
function customClay() {
  var clay = this;
  var keys = ['COLOR_FILL', 'COLOR_LINES', 'COLOR_LINES_FILL',
              'COLOR_DIGITS', 'COLOR_TEXT'];
  clay.on(clay.EVENTS.AFTER_BUILD, function () {
    var theme = clay.getItemByMessageKey('THEME');
    function update() {
      var custom = theme.get() === '99';
      keys.forEach(function (k) {
        var item = clay.getItemByMessageKey(k);
        if (custom) { item.show(); } else { item.hide(); }
      });
      var head = clay.getItemById('customHeading');
      if (custom) { head.show(); } else { head.hide(); }
    }
    update();
    theme.on('change', update);
  });
}

var clay = new Clay(clayConfig, customClay);
