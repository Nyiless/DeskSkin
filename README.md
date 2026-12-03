# DeskSkin

### Desktop widgets for the Windows 11 wallpaper layer

DeskSkin brings useful, customizable widgets directly to your Windows desktop. Add clocks, system monitors, weather, network information, and more—all without installing anything or cluttering your desktop with extra windows.

---

## Getting Started

1. Double-click **`DeskSkin.exe`** to launch DeskSkin.
2. A demo clock will appear on your desktop.
3. Look for the DeskSkin tray icon near the Windows taskbar clock.
4. Open the tray menu or the DeskSkin interface to explore your widgets.

> **Portable by design:** DeskSkin does not require installation. All application files can stay in one folder.

## Using Widgets

| Action | What it does |
| --- | --- |
| **Left-click and drag** | Move a widget around your desktop |
| **Right-click a widget** | Open its context menu |

A widget's context menu includes:

- **Enabled** — Show or hide the widget.
- **Lock position** — Prevent accidental movement.
- **Click-through** — Allow mouse clicks to pass through the widget.
- **Edit skin file** — Open the widget's `.ini` file.
- **Reset position** — Return the widget to its default position.

Widget positions and options are saved automatically in `settings.ini`.

## Widget Library

Open **Widget Library** from the sidebar to browse and manage DeskSkin widgets.

The library includes **26 ready-made widgets**, including the illustro suite and independent DeskSkin widgets inspired by popular community suites.

### Library features

- **Search** — Find widgets by name.
- **Filter** — Browse widgets by category.
- **Favorites** — Save frequently used widgets.
- **Live preview** — Preview widgets before installing them.
- **Install / Uninstall** — Add or remove built-in widgets.
- **Enable / Disable** — Control which installed widgets appear.
- **Customize** — Change widget colors and available options.
- **Import skin** — Add your own DeskSkin skins from `.ini` or `.zip` files.

### Included widgets

The built-in illustro suite includes:

| Widget | Description |
| --- | --- |
| **Clock** | Displays the current time, day, and date. |
| **System** | Monitors CPU load, RAM usage, and swap memory with progress bars. |
| **Disk (1 Disk)** | Displays used and available storage for one drive. |
| **Disk (2 Disks)** | Monitors storage across two drives. |
| **Network** | Displays upload/download activity and external IP information. |
| **Google** | Provides a Google search widget. |
| **Feeds** | Displays RSS feed content. |
| **Recycle Bin** | Provides desktop access to the Recycle Bin. |
| **Welcome** | Displays the illustro welcome widget. |

The library also includes independent DeskSkin versions of widgets inspired by popular community suites, along with the experimental **Translucent Taskbar**.

> **No downloads required:** All built-in widgets are included with DeskSkin. Installing them does not download additional files.

## Astro Weather

Astro Weather provides detailed weather information directly on your desktop.

### Weather information

- Current conditions
- Feels-like temperature
- Humidity
- Chance of rain
- UV index
- Visibility
- Wind speed and direction
- Sunrise and sunset times

### Forecast views

Switch directly on the widget between:

- **12-Hour Forecast**
- **7-Day Forecast**

### Weather alerts

Astro Weather automatically generates an alert banner based on the live forecast. It can highlight conditions such as:

- Storms
- Strong winds
- Heavy rain
- Ice
- Extreme heat or cold
- Fog
- Very high UV levels

> **Note:** These alerts are generated from forecast data. They are not official government weather warnings.

### Updating Astro Weather

If you installed an older version of Astro Weather, uninstall it and install it again through Widget Library to receive the updated layout.

Your saved city and unit preferences will be preserved.

## Online Features & Privacy

DeskSkin is designed to work without accounts or API keys.

Some widgets use online services when installed:

| Feature | Service |
| --- | --- |
| Weather data | Open-Meteo |
| RSS feeds | The website hosting your selected feed |
| Automatic location lookup | ipwho.is |
| Now-playing information | Spotify desktop app |
| Audio visualizers | Your PC's audio output |

Online widgets only contact their relevant services when installed and used.

- No accounts are required.
- No API keys are required.
- Spotify now-playing information is read from the Spotify desktop app.
- Visualizers listen to your PC's audio output.

## Managing DeskSkin

Right-click the DeskSkin tray icon to access the main controls.

| Option | Description |
| --- | --- |
| **Refresh** | Reload DeskSkin and its skins. |
| **Skins** | Access the available skins. |
| **Reset all positions** | Restore all widget positions. |
| **Start with Windows** | Enable or disable automatic startup. |
| **Open skins folder** | Open the folder containing your skins. |
| **Exit** | Close DeskSkin. |

You can also click the tray icon to open its menu.

## Creating & Importing Skins

DeskSkin skins are stored as `.ini` files inside the `Skins` directory.

```text
DeskSkin/
└── Skins/
    ├── Demo/
    │   └── Demo.ini
    ├── Astro Weather/
    │   └── AstroWeather.ini
    └── Your Skin/
        └── YourSkin.ini
```

Each `.ini` file represents one skin. You can create your own skins, edit existing ones, or import skins through Widget Library.

### Skin syntax

The skin system supports:

- **String meters** — Display text.
- **Bar meters** — Display values using progress bars.
- **Variables** — Reusable values using `#VariableName#`.
- **Mouse actions** — Run actions when a widget is clicked.

Example action:

```ini
LeftMouseUpAction=Open:<target>
```

For a working syntax reference, see:

`Skins\Demo\Demo.ini`

> **Security:** Only import or install skins you trust. Skin actions can open files, folders, and links.

### Automatic skin refreshing

When you save changes to a skin's `.ini` file, DeskSkin automatically reloads it. You do not need to restart the application after every edit.

## Files & Configuration

DeskSkin uses the following files and folders:

| File / Folder | Purpose |
| --- | --- |
| `DeskSkin.exe` | Main application executable. |
| `Skins/` | Contains installed skins and widget files. |
| `settings.ini` | Stores saved widget positions and options. |
| `DeskSkin.log` | Records diagnostics, including widget attachment and creation results. |

### Troubleshooting

If a widget does not appear or behave as expected, check `DeskSkin.log` for diagnostic information.

When reporting a bug, please include your `DeskSkin.log` file. This helps identify widget creation and attachment issues.

### Read-only folders

If DeskSkin is located in a read-only directory (such as `Program Files`), it automatically stores its data in:

```text
%APPDATA%\DeskSkin
```

## Start with Windows

DeskSkin can launch automatically whenever you sign in to Windows.

1. Right-click the DeskSkin tray icon.
2. Select **Start with Windows**.
3. Select it again to disable automatic startup.

This adds or removes a per-user Windows Run entry. Administrator permissions are not required.

## Uninstalling DeskSkin

DeskSkin does not require a traditional uninstaller.

1. Right-click the DeskSkin tray icon and select **Exit**.
2. Open the tray menu and disable **Start with Windows**, if enabled.
3. Delete the DeskSkin folder.

That's it—DeskSkin is removed.

---

<div align="center">

**DeskSkin**

*Your desktop, customized.*

</div>
