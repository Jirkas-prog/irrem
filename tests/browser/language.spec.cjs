const { test, expect } = require('@playwright/test');

for (const profile of ['clean', '0.3.2 upgrade']) {
  test(`display language is independent and survives restart: ${profile}`, async ({ page }) => {
    // Per-test simulated device storage. C++ tests cover the actual v3 binary migration.
    let saved = { display_language: 'cs' }, boots = 1;
    const writes = [];
    await page.route('**/api/settings', async route => {
      if (route.request().method() === 'POST') {
        const body = route.request().postDataJSON();
        saved = { ...saved, ...body }; writes.push(body); ++boots;
        await route.fulfill({ json: { ok: true, revision: boots } });
      } else {
        const response = await route.fetch();
        const original = await response.json();
        if (profile === 'clean') Object.assign(original, { ssid: '', mqtt_host: '', mqtt_user: '', wifi_password_set: false, mqtt_password_set: false });
        await route.fulfill({ json: { ...original, ...saved, revision: boots } });
      }
    });
    await page.route('**/api/catalog', async route => {
      const response = await route.fetch(); const data = await response.json();
      data.revision = boots;
      if (profile !== 'clean') data.buttons[0].name = 'Žluťoučký kůň';
      else data.buttons = [];
      await route.fulfill({ json: data });
    });
    await page.route('**/api/state', async route => {
      const response = await route.fetch();
      await route.fulfill({ json: { ...await response.json(), boot_id: `boot-${boots}`, revision: boots, key_count: profile === 'clean' ? 0 : 20 } });
    });
    await page.setViewportSize({ width: 340, height: 800 });
    await page.goto('/#system');
    const lcd = page.locator('[name="display_language"]');
    await expect(lcd).toHaveValue('cs');
    await expect(lcd).toHaveAccessibleName('Display language');
    await page.locator('#ui-language').selectOption('cs');
    await expect(lcd).toHaveAccessibleName('Jazyk displeje');
    await lcd.selectOption('en');
    await page.locator('#ui-language').selectOption('en');
    await expect(lcd).toHaveValue('en'); // keep the unsaved draft
    expect(writes).toEqual([]);
    await page.locator('#system-form button').click();
    await expect(page.locator('#notice')).toHaveText('Settings saved. The device is restarting.');
    expect(saved.display_language).toBe('en');
    await page.reload();
    await expect(lcd).toHaveValue('en');
    await expect(page.locator('#ui-language')).toHaveValue('en');
    await page.locator('#ui-language').selectOption('cs');
    await expect(lcd).toHaveValue('en');
    await lcd.selectOption('cs');
    await page.locator('#system-form button').click();
    await expect(page.locator('#notice')).toHaveText('Nastavení uloženo. Zařízení se restartuje.');
    await page.reload();
    await expect(lcd).toHaveValue('cs');
    await expect(page.locator('#ui-language')).toHaveValue('cs');
    const bounds = await lcd.boundingBox();
    expect(bounds.x).toBeGreaterThanOrEqual(0);
    expect(bounds.x + bounds.width).toBeLessThanOrEqual(340);
    if (profile !== 'clean') {
      await page.locator('a[href="#buttons"]').click();
      await expect(page.locator('#button-list strong').first()).toHaveText('Žluťoučký kůň');
    }
    expect(writes.map(x => x.display_language)).toEqual(['en', 'cs']);
  });
}

test('both languages preserve draft settings and user names without sending configuration writes', async ({ page }) => {
  const errors = [];
  page.on('pageerror', error => errors.push(error.message));
  await page.goto('/');
  await expect(page.locator('#connection')).toHaveText('Device connected');
  await expect(page.locator('#virtual-grid .virtual-key')).toHaveCount(20);
  await page.locator('a[href="#wifi"]').click();
  await page.locator('[name="ssid"]').fill('My unchanged network');
  await page.locator('[name="wifi_password"]').fill('example-test-password');
  const writes = [];
  page.on('request', request => { if (request.method() === 'POST') writes.push(request.url()); });
  await page.locator('#ui-language').selectOption('cs');
  await expect(page.locator('html')).toHaveAttribute('lang', 'cs');
  await expect(page.locator('#connection')).toHaveText('Zařízení připojeno');
  await expect(page.locator('#page-wifi h1')).toHaveText('Doma ve vaší síti.');
  await expect(page.locator('[name="ssid"]')).toHaveValue('My unchanged network');
  await expect(page.locator('[name="wifi_password"]')).toHaveValue('example-test-password');
  await page.locator('#ui-language').selectOption('en');
  await expect(page.locator('#page-wifi h1')).toHaveText('At home on your network.');
  await expect(page.locator('[name="wifi_password"]')).toHaveValue('example-test-password');
  await page.locator('a[href="#buttons"]').click();
  await expect(page.locator('#button-list strong').first()).toHaveText('retez_on');
  await expect(page.locator('#virtual-grid .virtual-key')).toHaveCount(20);
  expect(writes).toEqual([]);
  expect(errors).toEqual([]);
});

test('an explicit language survives a reload and translates backend status messages', async ({ page }) => {
  await page.goto('/');
  await expect(page.locator('#connection')).toHaveText('Device connected');
  await page.locator('#ui-language').selectOption('cs');
  await page.reload();
  await expect(page.locator('#ui-language')).toHaveValue('cs');
  await expect(page.locator('html')).toHaveAttribute('lang', 'cs');
  await page.locator('#ui-language').selectOption('en');
  await page.locator('a[href="#mqtt"]').click();
  await expect(page.locator('#mqtt-detail')).toHaveText('Connected');
  await expect(page.locator('#mqtt-secret')).toHaveText('A password is saved.');
});

test('Czech browser preference and unavailable storage both work', async ({ browser }) => {
  const context = await browser.newContext({ locale: 'cs-CZ' });
  const page = await context.newPage();
  await page.addInitScript(() => {
    Object.defineProperty(Storage.prototype, 'getItem', { value() { throw new Error('storage disabled'); } });
    Object.defineProperty(Storage.prototype, 'setItem', { value() { throw new Error('storage disabled'); } });
  });
  await page.goto('http://127.0.0.1:18739');
  await expect(page.locator('#connection')).toHaveText('Zařízení připojeno');
  await page.locator('#ui-language').selectOption('en');
  await expect(page.locator('#connection')).toHaveText('Device connected');
  await expect(page.locator('html')).toHaveAttribute('lang', 'en');
  await context.close();
});

test('API errors and placeholders are localized without changing inserted values', async ({ page }) => {
  await page.goto('/');
  await expect(page.locator('#connection')).toHaveText('Device connected');
  await page.route('**/api/mqtt/reconnect', route => route.fulfill({ status: 400, contentType: 'application/json', body: JSON.stringify({ error: 'Neplatný požadavek.' }) }));
  await page.locator('a[href="#mqtt"]').click();
  await page.locator('#mqtt-reconnect').click();
  await expect(page.locator('#notice')).toHaveText('Invalid request.');
  await page.locator('#ui-language').selectOption('cs');
  await expect(page.locator('#notice')).toHaveText('Neplatný požadavek.');
  const values = await page.evaluate(() => [IRremI18n.t(undefined), IRremI18n.t('Chyba {0}', 'x{0}')]);
  expect(values).toEqual(['', 'Chyba x{0}']);
});

test('mobile header keeps the language selector reachable', async ({ page }) => {
  await page.setViewportSize({ width: 360, height: 800 });
  await page.goto('/');
  const selector = page.locator('#ui-language');
  await expect(selector).toBeVisible();
  const bounds = await selector.boundingBox();
  expect(bounds.x).toBeGreaterThanOrEqual(0);
  expect(bounds.x + bounds.width).toBeLessThanOrEqual(360);
  await selector.selectOption('cs');
  await expect(page.locator('html')).toHaveAttribute('lang', 'cs');
});

test('switching language does not falsely report reconnection after a network failure', async ({ page }) => {
  await page.goto('/');
  await expect(page.locator('#connection')).toHaveText('Device connected');
  await page.route('**/api/state', route => route.abort());
  await expect(page.locator('#connection')).toHaveText('Connection lost');
  await page.locator('#ui-language').selectOption('cs');
  await expect(page.locator('#connection')).toHaveText('Spojení přerušeno');
  await expect(page.locator('.virtual-key').first()).toBeDisabled();
  await page.locator('#ui-language').selectOption('en');
  await expect(page.locator('#connection')).toHaveText('Connection lost');
});
