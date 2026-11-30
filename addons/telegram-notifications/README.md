# Telegram Notifications

Part of [LightBurn Addons](../../README.md). Sends a Telegram message when LightBurn reports a completed engraving operation.

**Status:** implemented and validated by the user in LightBurn 2.2.01 with the rotary/split workflow. Automatic completion observation is restricted to the investigated LightBurn **2.2.01 Windows x64 executable hash** in the [research notes](../../docs/telegram-notifications-research.md). Initial investigation covers Galvo workflows; the reported manual validation covers the user's rotary/split setup. LightBurn 2.1.04 keeps its warp tools and can use Telegram connection tests, but automatic notifications cannot be enabled there.

## Install and connect your bot

This addon is currently mounted in the same native bridge and launcher as Taper Warp Tools. No extra DLL, Python service, Telegram desktop installation, or hosted server is needed.

1. Run root `build.cmd` from an x64 Visual Studio tools prompt. The integrated launcher and bridge are in `addons/taper-warp-tools/build/`.
2. Save your work and close LightBurn. Run `TaperWarpTools.exe` yourself and open **Addons > Telegram Notifications...**.
3. Paste the token provided by [BotFather](https://t.me/BotFather) into **Bot token**. The field masks the token.
4. Open your bot's private chat in Telegram and send `/start`.
5. Click **Find chat**. If exactly one private chat with a `/start` message is present in the returned updates, its numeric ID is placed in **Chat ID**. This does not save or enable notifications.
6. Check the ID and click **Send test message**. Verify that the message reaches your own Telegram chat.
7. Check **Notify when an operation finishes** and click **Save**. Close the panel and perform the manual checks below.

Use a dedicated bot. Find chat does not remove webhooks, acknowledge updates, or choose between multiple private chats. If discovery reports a webhook/conflicting reader or multiple chats, use your own known Chat ID manually or a dedicated bot. Groups can be configured with a numeric group Chat ID and the necessary bot permissions; automatic discovery intentionally selects only private chats.

The Save button applies the current token, destination, and enabled state. Closing without Save leaves the previous saved configuration active. Discovery and test buttons use the current field values, including unsaved changes.

## Settings and updates

The token, Chat ID, and enabled state are stored in **Windows Credential Manager**, under the generic credential `LightBurnAddons/Telegram/v1`, for the current Windows user on this computer. They are independent of `taper-tools.ini` and survive changes to the launcher folder. Copying a build to another computer does not copy Telegram credentials.

To disable future notifications, uncheck the notification option and Save. Queued completion requests are discarded on configuration changes; a request already being sent can still finish. **Forget settings** disables notifications and deletes the stored credential immediately. This does not change geometry or position profiles.

Request results and the latest completion delivery status appear in the panel. Tokens, request URLs, artwork, and project names are not written to addon logs or included in messages.

## Completion behavior

The addon passively observes event type 1025 on the verified main-window QObject. It leaves LightBurn's normal event handling and sound preference unchanged. It does not call controller completion routines or alter document geometry.

Starting in 0.4.1, repeated completion announcements are deduplicated using the controller worker's execution-start timer and identity on the verified JCZ/EZCad3/BSL layouts. This distinguishes executions independently of their displayed completion timestamp; two jobs completed in the same second remain eligible. If a stable identity cannot be read, the addon preserves the native event instead of guessing from a time window. Diagnostic lines report whether an event was new, repeated, or lacked an identity, without recording credentials or raw addresses. The user has confirmed notification behavior in the rotary/split workflow after this correction.

Messages contain a completion notice and the PC's local completion date and time. They do not claim to measure physical engraving quality. Duration and project/device names are not part of this first version.

Networking runs in a worker thread with timeouts and a bounded queue. The sender retries once only after an explicit Telegram rate-limit rejection with a delay of at most 15 seconds. A connection failure or lost response is not automatically retried, because the message might already have arrived. The panel reports the error; exactly-once delivery under network failure is not guaranteed. Pending requests are discarded when LightBurn closes.

## Manual checks

The user has validated notifications in the rotary/split workflow. Use the following checklist when testing another setup or a future compatibility update; it is not a list of tests individually reported by the user. Start with a disposable project and verify:

- Test message reaches the intended chat.
- A normally completed operation produces one notification, including with LightBurn's completion sound disabled.
- Pause alone produces no notification; resume and complete produces one.
- Stop, external Stop, framing alone, transfer failure, and device disconnection do not produce a false success notice.
- Advanced-framing marking produces an appropriate notice.
- A rotary job with multiple slices notifies after the final slice. Check repeat/split marking separately.
- Two short jobs in succession both notify.
- Disabling and saving stops future notifications, including after restart.
- Offline operation leaves the editor responsive and reports an error in the panel.

Static investigation establishes the ordinary JCZ Stop branch separately from completion. It does not prove every fault or controller path; report unexpected cases with the exact workflow and controller model.

## Developer checks

Root `build.cmd` builds the integrated bridge and runs all standalone tests. `build.cmd telegram-notifications` builds and runs just the Telegram protocol/service tests, and builds the optional Qt observer check. These tests use synthetic responses and never contact a real bot or write credentials.

For an optional separate-process ABI test against an existing Qt installation:

```bat
addons\telegram-notifications\build\test_qt_observer.exe "C:\Program Files\LightBurn\Qt6Core.dll"
```

This loads QtCore into a test process, constructs a QCoreApplication and private QObjects, and verifies passive delivery and removal. It does not launch or attach to LightBurn. The initial check was run against Qt 6.11.2; the exact host build remains gated separately.

Implementation references: [Telegram Bot API](https://core.telegram.org/bots/api#sendmessage), [QObject event filters](https://doc.qt.io/qt-6/qobject.html#installEventFilter), and the local [static investigation](../../docs/telegram-notifications-research.md).
