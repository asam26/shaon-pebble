var night = require('./common/night');

module.exports = [
  { type: 'heading', defaultValue: 'Shaon Face' },
  {
    type: 'section',
    items: [
      { type: 'heading', size: 4, defaultValue: 'Language' },
      {
        type: 'select',
        messageKey: 'Hebrew',
        label: 'Watchface',
        defaultValue: '1',
        options: [
          { label: 'Hebrew, halachic hours', value: '1' },
          { label: 'English, 24-hour clock', value: '0' }
        ]
      }
    ]
  },
  {
    type: 'section',
    items: [
      { type: 'heading', size: 4, defaultValue: 'Location' },
      {
        type: 'select',
        messageKey: 'Place',
        label: 'Sunrise and sunset for',
        defaultValue: 'phone',
        options: [
          { label: 'Where my phone is', value: 'phone' },
          { label: 'A US zip code', value: 'zip' }
        ]
      },
      {
        type: 'input',
        messageKey: 'Zip',
        label: 'Zip code',
        defaultValue: '',
        attributes: { inputmode: 'numeric', maxlength: 5, placeholder: '10001' }
      },
      {
        type: 'text',
        defaultValue: 'Your location, rounded to about a kilometer, or your zip code is sent to hebcal.com to look up the times.'
      }
    ]
  },
  night,
  { type: 'submit', defaultValue: 'Save' }
];
