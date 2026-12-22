var night = require('./common/night');

module.exports = [
  { type: 'heading', defaultValue: 'The Folding Road' },
  {
    type: 'section',
    items: [
      { type: 'heading', size: 4, defaultValue: 'Location' },
      {
        type: 'select',
        messageKey: 'Place',
        label: 'Shabbat and holiday times for',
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
        defaultValue: 'The horses rest on Shabbat and holidays. Your location, rounded to about a kilometer, or your zip code is sent to hebcal.com for the times.'
      }
    ]
  },
  night,
  { type: 'submit', defaultValue: 'Save' }
];
