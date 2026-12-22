var night = require('./common/night');

module.exports = [
  { type: 'heading', defaultValue: 'Hitbonenut' },
  {
    type: 'section',
    items: [
      { type: 'heading', size: 4, defaultValue: 'Location' },
      {
        type: 'select',
        messageKey: 'Place',
        label: 'Prayer times and Jerusalem\'s direction for',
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
        defaultValue: 'Your location, rounded to about a kilometer, or your zip code is sent to hebcal.com for the times.'
      }
    ]
  },
  {
    type: 'section',
    items: [
      { type: 'heading', size: 4, defaultValue: 'Customs' },
      {
        type: 'select',
        messageKey: 'Customs',
        label: 'Latest Shema and Shacharit',
        defaultValue: 'gra',
        options: [
          { label: 'Vilna Gaon (GRA)', value: 'gra' },
          { label: 'Magen Avraham (MGA)', value: 'mga' }
        ]
      }
    ]
  },
  night,
  { type: 'submit', defaultValue: 'Save' }
];
