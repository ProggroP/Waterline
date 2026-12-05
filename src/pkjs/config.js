// Clay configuration page. User-facing text in English.
// messageKey must match package.json exactly.
// THEME values are indices into THEMES in main.c; 99 means custom colours.
module.exports = [
  {
    "type": "heading",
    "defaultValue": "Waterline"
  },
  {
    "type": "text",
    "defaultValue": "The big number is the hour. The black from the top pushes the colour down to the current minute: every line is 5 minutes, the thick lines mark :15, :30 and :45."
  },
  {
    "type": "section",
    "items": [
      { "type": "heading", "defaultValue": "Look" },
      {
        "type": "select",
        "messageKey": "THEME",
        "label": "Colour theme",
        "defaultValue": "0",
        "options": [
          { "label": "Ocean",    "value": "0" },
          { "label": "Lagoon",   "value": "1" },
          { "label": "Forest",   "value": "2" },
          { "label": "Mint",     "value": "3" },
          { "label": "Ember",    "value": "4" },
          { "label": "Amber",    "value": "5" },
          { "label": "Sunset",   "value": "6" },
          { "label": "Violet",   "value": "7" },
          { "label": "Rose",     "value": "8" },
          { "label": "Lime",     "value": "9" },
          { "label": "Graphite", "value": "10" },
          { "label": "Custom",   "value": "99" }
        ]
      }
    ]
  },
  {
    "type": "section",
    "items": [
      { "type": "heading", "id": "customHeading", "defaultValue": "Custom colours" },
      { "type": "color", "messageKey": "COLOR_FILL",       "defaultValue": "0055AA", "label": "Level colour" },
      { "type": "color", "messageKey": "COLOR_LINES",      "defaultValue": "0000AA", "label": "Lines on background" },
      { "type": "color", "messageKey": "COLOR_LINES_FILL", "defaultValue": "55AAFF", "label": "Lines on level colour" },
      { "type": "color", "messageKey": "COLOR_DIGITS",     "defaultValue": "FFFFFF", "label": "Hour" },
      { "type": "color", "messageKey": "COLOR_TEXT",       "defaultValue": "FFFFFF", "label": "Date, steps, battery" }
    ]
  },
  {
    "type": "section",
    "items": [
      { "type": "heading", "defaultValue": "Show" },
      { "type": "toggle", "messageKey": "SHOW_DATE",    "label": "Date",          "defaultValue": true },
      { "type": "toggle", "messageKey": "SHOW_STEPS",   "label": "Steps today",   "defaultValue": true },
      { "type": "toggle", "messageKey": "SHOW_BATTERY", "label": "Battery dots",  "defaultValue": true }
    ]
  },
  {
    "type": "submit",
    "defaultValue": "Save"
  }
];
