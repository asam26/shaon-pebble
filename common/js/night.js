// The settings page section for the nightly update, the same in every Shaon app.

module.exports = {
  type: 'section',
  items: [
    { type: 'heading', size: 4, defaultValue: 'Nightly update' },
    {
      type: 'select',
      messageKey: 'NightHour',
      label: 'Update from the phone at',
      defaultValue: '3',
      options: [
        { label: '12 AM', value: '0' },
        { label: '1 AM', value: '1' },
        { label: '2 AM', value: '2' },
        { label: '3 AM', value: '3' },
        { label: '4 AM', value: '4' },
        { label: '5 AM', value: '5' }
      ]
    },
    {
      type: 'text',
      defaultValue: 'The watch only needs Bluetooth for this. The rest of the day it can be in airplane mode. Nothing is updated on Shabbat and holidays.'
    }
  ]
};
