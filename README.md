# Karissa UI - ESP32-S3 Touchscreen Educational System

A complete educational UI for the Waveshare 7" ESP32-S3 touchscreen, designed for a 12-year-old student. Features study quizzes, Bible verses, games, snake tank monitoring, and calendar.

## Hardware Requirements

- **Display**: Waveshare ESP32-S3-7.0-inch development kit
  - 7" RGB LCD (1024×600 resolution)
  - GT911 capacitive touch controller
  - ESP32-S3 with 8MB PSRAM
- **Storage**: MicroSD card (64GB recommended, FAT32 formatted)
- **Optional**: ESP32-C3 + BME280 sensor node for snake tank monitoring

## Features

### 1. Home Screen
- Robot-snake mascot themed dashboard
- Quick access to all features
- Daily Bible verse display

### 2. Snake Tank Dashboard
- Temperature and humidity monitoring (placeholder until ESP32-C3 sensor ready)
- Camera feed placeholder
- Science mini-quizzes about reptile care

### 3. Study Zone (Missouri Learning Standards - 6th Grade)
- **Math**: Ratios, rational numbers, expressions, geometry, statistics
- **Science**: Ecosystems, heredity, weather, plate tectonics, matter
- **ELA**: Reading comprehension, grammar, writing, figurative language
- **History**: Ancient civilizations, geography, early American history
- **STEM**: Engineering design process, coding concepts, robotics
- **Bible**: KJV verses organized by topic (Love, Wisdom, Courage, Kindness, Faith, Hope)

### 4. Games (2-Player Local)
- **Checkers**: Classic rules with king promotion
- **Chess**: Simplified rules (capture the king to win)
- **Connect 4**: Standard 4-in-a-row gameplay

### 5. Calendar
- Monthly view with navigation
- Event tracking (Tank care, Tests, Projects, Birthdays, Holidays)
- Today highlighting

## Building the Project

### Prerequisites
1. ESP-IDF v5.3.x installed
2. Waveshare ESP32-S3 board support

### Build Steps

```bash
cd karissa_ui
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

## SD Card Setup

### 1. Format the SD Card
- Format as **FAT32**
- Allocation unit size: 32KB recommended

### 2. Copy Content Files
Copy the entire contents of `sdcard_content/` to the root of the SD card:

```
SD Card Root/
├── bible/
│   └── kjv.json
├── study/
│   ├── math.json
│   ├── science.json
│   ├── ela.json
│   ├── history.json
│   └── stem.json
├── progress/
│   └── (created automatically)
└── calendar/
    └── events.json (optional)
```

### 3. Insert SD Card
Insert the SD card into the Waveshare display's SD card slot.

## Content Files Format

### Study Questions (JSON)
```json
{
  "subject": "Math",
  "questions": [
    {
      "question": "What is 2 + 2?",
      "options": ["3", "4", "5", "6"],
      "correct": 1,
      "explanation": "2 + 2 equals 4",
      "difficulty": 1,
      "topic": "Addition"
    }
  ]
}
```

### Bible Verses (JSON)
```json
{
  "verses": [
    {
      "book": "John",
      "chapter": 3,
      "verse": 16,
      "text": "For God so loved the world...",
      "topic": "love",
      "keywords": "salvation,believe"
    }
  ]
}
```

## ESP32-C3 Sensor Integration (Future)

When your ESP32-C3 + BME280 sensor node is ready:

1. Connect to the same WiFi network
2. Configure to send UDP JSON to port 5000:
   ```json
   {"temp_f": 77.1, "humidity": 59.8}
   ```
3. Edit `sensors.c` and set `USE_SIMULATED_DATA` to `0`
4. Rebuild and flash

## Progress Tracking

Student progress is automatically saved to the SD card:
- Questions answered per subject
- Correct answer count
- Current and best streaks
- Mastery level (percentage)
- Bible verses read
- Daily goals progress

## Customization

### Adding Questions
Edit the JSON files in `sdcard_content/study/` to add more questions.

### Adding Bible Verses
Add verses to `sdcard_content/bible/kjv.json` following the existing format.

### Adding Calendar Events
Create `sdcard_content/calendar/events.json` with custom events.

## Visual Theme

- **Background**: Deep gray/matte black (#1A1A2E)
- **Primary Accent**: Neon green (#00FF88)
- **Secondary Accent**: Neon pink (#FF69B4)
- **Fonts**: Montserrat (14, 16, 22, 28pt)

## License

Educational use. Bible content from King James Version (Public Domain).

## Troubleshooting

### Display not working
- Check RGB timing parameters in `main.c`
- Verify all GPIO pin assignments match your board

### Touch not responding
- Verify I2C pins for GT911
- Check touch reset and interrupt pins

### SD card not mounting
- Ensure FAT32 format
- Check SPI pin assignments in `sdcard.c`
- Try a different SD card

### Content not loading
- Verify JSON file format
- Check file paths match expected locations
- Look for parsing errors in serial monitor
