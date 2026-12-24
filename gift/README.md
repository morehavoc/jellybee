# 🐝 Jellybee

**For Danny · Christmas 2026**  
1 of 1. Be gentle. No stunt double.

[Open the one-page printable guide](Jellybee.pdf)

## Your first bean

1. **Fill the hopper.** Lift the jar, add Jelly Belly beans no more than two-thirds of the way up to the bee, replace the jar and put the dish below the chute.
2. **Plug in** using the supplied charger and cable.
3. **Join Jellybee-Setup** in your phone’s Wi-Fi settings. The blue lights circle when it’s ready. Allow up to a minute.
4. **Choose your home network** in the pop-up or at [192.168.4.1](http://192.168.4.1). Use trusted 2.4 GHz Wi-Fi. Enter the password, tap **Join** and let Jellybee restart.
5. **Reconnect your phone to home Wi-Fi.** Open [jellybee.local](http://jellybee.local) and tap **Get key → Authorize**. Repeat this step on a new phone.
6. **Tap 1, 3 or 5.** Ding! Payday.

Moving house? Power up, wait a minute and repeat steps 3–5.

## What the lights mean

| Lights | What’s happening |
| --- | --- |
| Blue chase | Ready for Wi-Fi setup |
| Slow chase | Ready to dispense |
| Fast chase | Dispensing |
| Warm flash | A bean passed the sensor |
| Blinking amber | Drops stopped. Check the hopper. If it’s full, the wheel may be stuck. |
| Pulsing red | Automatic jam recovery gave up. |

If the wheel pauses and backs up, let it finish. Jellybee keeps counting. **Unplug before clearing the wheel or chute.**

## API and Claude Code

On home Wi-Fi, open **Settings → Key → Show key**. Replace KEY below with your key and keep it private. Use a trusted network because anyone on it can control Jellybee.

To dispense three beans, run

```sh
curl http://jellybee.local/api/dispense -H 'Authorization: Bearer KEY' \
  -H 'Content-Type: application/json' -d '{"count":3}'
```

To connect Claude Code, run

```sh
claude mcp add --transport http jellybee http://jellybee.local/mcp \
  --header 'Authorization: Bearer KEY'
```

Try “Claude, check Jellybee’s daily allowance.”

[Full API reference on your Jellybee](http://jellybee.local/api/docs)

*Other beans void the warranty. Actual bees void it faster.*
