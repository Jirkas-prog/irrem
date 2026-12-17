# IRrem

[English](README.md) · [Česky](README.cs.md)

Infračervený ovladač na ESP32 s místním webem, virtuálními tlačítky a MQTT pro Home Assistant a Node-RED. Deska: původní TTGO T-Display.

[![Virtuální ovladač s osmi ukázkovými tlačítky pro zapnutí, stmívání a scény](docs/previews/irrem.webp)](docs/previews/irrem.webp)

_Webové rozhraní se vzorovými tlačítky. Každému přiřadíte IR signál a příkazy._

[Úplný katalog projektů](https://github.com/Jirkas-prog/Jirkas-prog/blob/main/catalog.cs.md)

## Čeština a angličtina

Web podporuje **EN/CZ**. Jazyk zvolíte v horní liště; prohlížeč si výběr pamatuje při další návštěvě. Poprvé se použije čeština pro český prohlížeč, jinak angličtina. Přepnutí funguje i při nedostupném úložišti prohlížeče.

Vlastní názvy tlačítek a příkazů, zadané hodnoty i hesla zůstávají beze změny. Jazyk webu je místní volba prohlížeče. Překládají se nabídky, stavové zprávy, diagnostika, chyby i zprávy aktualizace firmwaru.

V **Systém → Jazyk displeje** vyberete češtinu (`cs`) nebo angličtinu (`en`) a nastavení uložíte. Tato nezávislá volba se ukládá do zařízení, přežije restart a je součástí úplné zálohy. Při přechodu z 0.3.2 zůstane na LCD čeština. České akcenty se vykreslují nad drobným vestavěným písmem; jiné nepodporované znaky se pouze na LCD zobrazí jako jeden `?` za znak. Dlouhé řádky se zkracují na hranici znaků. Uložená jména ani hodnoty protokolu se nepřekládají.

## Deska a zapojení

Použijte **původní ESP32 TTGO T-Display**, 4 MB flash, displej ST7789 135 × 240; konfigurace nepatří k T-Display S3. Signál přijímače připojte na GPIO25, zem na GPIO26 a napájení na GPIO27 podle stávajícího zapojení přijímače s malým odběrem. Před zapojením ověřte pořadí pinů přijímače a kompatibilitu s 3,3 V. GPIO26 je nastaven na nízkou úroveň a GPIO27 na vysokou; neslouží jako univerzální napájecí zdroj. Tlačítko desky na GPIO35 přepíná displej. Podržení GPIO0 na tři sekundy při odpojené Wi-Fi spustí záložní přístupový bod.

## Sestavení a nastavení

Firmware **0.3.3** sestavíte pomocí [PlatformIO](https://docs.platformio.org/en/latest/platforms/espressif32.html). Závislosti a deska jsou pevně určené v `platformio.ini`:

```sh
pio run -e tdisplay
```

Pro první instalaci přes USB vyberte sériový port desky a spusťte `pio run -e tdisplay -t upload --upload-port PORT`, kde `PORT` nahradíte vybraným portem. Příkaz zapíše firmware a dodanou tabulku oddílů. Zachovejte `partitions.csv`: nastavení má vlastní NVS oddíl 128 KiB, každý OTA oddíl má 1 966 080 bajtů. Projekt neposkytuje hotové binární soubory ani automatické aktualizace firmwaru ze Storu; karta Storu otevírá návod sestavení.

Wi-Fi a MQTT nastavíte na webu zařízení. Bez nastavené Wi-Fi nebo po 30 sekundách odpojení zařízení otevře síť `IRrem-…`. Připojte se k tomuto **otevřenému přístupovému bodu** a navštivte `http://192.168.4.1`. Po připojení použijte IP z displeje nebo `http://irrem.local`; samotné `http://irrem` navíc závisí na DNS vaší sítě. Přístupový bod se po připojení do sítě vypne. Používejte důvěryhodnou místní síť: web nastavení nemá přihlášení ani HTTPS.

Příklad MQTT: adresa `mqtt.example.org`, port `1883`, základní téma `wifi2mqtt`. Adresu a přihlašovací údaje nahraďte vlastním dostupným brokerem. Zadává se jméno bez `mqtt://` a portu; interní jména doplňků Home Assistantu nemusí být z ESP32 dostupná. TLS vyžaduje CA certifikát brokeru. Přístupy a úplné zálohy uchovávejte soukromě.

## Aktualizace a obnova

1. Před aktualizací stáhněte **Tlačítka → Záloha** i **Systém → Úplná záloha**. Úplná záloha obsahuje přístupy k Wi-Fi a MQTT.
2. Sestavte nové zdroje. Při kompatibilním rozdělení flash vyberte `.pio/build/tdisplay/firmware.bin` v **Systém → Aktualizace firmwaru · OTA**, případně nahrajte firmware přes USB. Nepřerušujte napájení. Automatické testy do desky nic nenahrávají.
3. Verze 0.3.3 načte nastavení z 0.3.2 i úplné zálohy `IRREM03`; zachová tlačítka, příkazy, síť a čas zhasnutí displeje. Zapisuje nastavení verze 4 a úplné zálohy `IRREM04`. Zálohy samotných tlačítek zůstávají `IRREM03`. Před potvrzením obnovy zkontrolujte náhled.
4. Při výpadku Wi-Fi počkejte na záložní přístupový bod a opravte nastavení. GPIO35 rozsvítí zhasnutý displej. Pokud firmware nenaběhne, použijte USB; podle potřeby držte GPIO0 při resetu pro vstup do režimu nahrávání ESP32 a potom jej uvolněte.
5. Pro návrat na 0.3.2 si ponechte **úplnou zálohu před aktualizací**: starší firmware nečte systémové nastavení verze 4. V režimu USB nahrávání příkaz `python -m esptool --chip esp32 --port PORT erase_region 0x10000 0x20000` smaže pouze nastavení IRrem. Nahrajte sestavení staré verze a obnovte její starou úplnou zálohu. Reset ztratí nezálohovaná nastavení. Pro úplné odstranění IRrem příkaz `pio run -e tdisplay -t erase --upload-port PORT` smaže celou flash; poté je třeba nahrát jiný firmware.

USB obnova, OTA i elektrické chování vyžadují ověření na skutečné desce. Viz [výsledky a omezení testů](VALIDATION.md) a [změny verzí](CHANGELOG.md).

## Testy

Po stažení knihoven sestavením PlatformIO spusťte ve Windows s C++ nástroji Visual Studio 2022 `tools/test-core.cmd`: pět hostitelských sad testů. Prohlížečové testy používají místní simulaci bez připojení ESP32:

```sh
npm ci
npx playwright install chromium
npm run test:web
```

Pro ruční zkoušku webu spustí `node tests/web.cjs` stejnou simulaci. Rozsah provedených kontrol je v [VALIDATION.md](VALIDATION.md).

## Obsah a podmínky používání

Repozitář obsahuje zdroje, konfiguraci sestavení a testy. Přístupy, záznamy instalací, zálohy zařízení a sestavený firmware nepatří do Gitu. Vlastní nastavení vyplňte místně. Závislosti a jejich licence popisuje [THIRD_PARTY.md](THIRD_PARTY.md).

Projekt zatím nemá společný licenční soubor. Samotné veřejné zpřístupnění nedává licenci k opětovnému použití či šíření původního kódu; viz [vysvětlení licencí GitHubu](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/licensing-a-repository). Cizí komponenty si ponechávají své licence. Firmware používejte s kompatibilní deskou a před použitím k ovládání osvětlení ověřte jeho chování.

[Projekty Jirkas-prog](https://github.com/Jirkas-prog) · [Doplňky pro Home Assistant](https://github.com/Jirkas-prog/home-assistant-addons)
