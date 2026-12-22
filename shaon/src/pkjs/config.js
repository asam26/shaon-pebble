var night = require('./common/night');

module.exports = [
  { type: 'heading', defaultValue: 'Shaon' },
  {
    type: 'section',
    items: [
      { type: 'heading', size: 4, defaultValue: 'Location' },
      {
        type: 'select',
        messageKey: 'Place',
        label: 'Times and weather for',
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
        defaultValue: 'Your location, rounded to about a kilometer, or your zip code is sent to hebcal.com for the times. The location is also sent to open-meteo.com for the weather.'
      }
    ]
  },
  {
    type: 'section',
    items: [
      { type: 'heading', size: 4, defaultValue: 'Customs' },
      {
        type: 'select',
        messageKey: 'Shema',
        label: 'Latest Shema',
        defaultValue: 'gra',
        options: [
          { label: 'Vilna Gaon (GRA)', value: 'gra' },
          { label: 'Magen Avraham (MGA)', value: 'mga' }
        ]
      },
      {
        type: 'select',
        messageKey: 'Levana',
        label: 'Kiddush Levana opens',
        defaultValue: '3',
        options: [
          { label: '3 days after the new moon', value: '3' },
          { label: '7 days after the new moon', value: '7' }
        ]
      }
    ]
  },
  {
    type: 'section',
    items: [
      { type: 'heading', size: 4, defaultValue: 'Weather' },
      {
        type: 'select',
        messageKey: 'Units',
        label: 'Units',
        defaultValue: 'us',
        options: [
          { label: 'Fahrenheit and miles per hour', value: 'us' },
          { label: 'Celsius and kilometers per hour', value: 'metric' }
        ]
      }
    ]
  },
  night,
  { type: 'submit', defaultValue: 'Save' }
];
