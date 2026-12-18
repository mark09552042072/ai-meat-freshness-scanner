# Competition demo run-through (about 60 seconds)

## Before presenting

- Deploy the repository to Cloudflare Pages so `index.html` and `functions/api/analyze.js` are served together.
- In Cloudflare Pages settings, set `DEMO_TOKEN` and at least one provider API secret (`GEMINI_API_KEY`, `OPENAI_API_KEY`, or `ANTHROPIC_API_KEY`). Gemini alone is enough for the demo. Do not copy model keys into the browser source or repository.
- Open the deployed site and test Demo mode first. Then test one real provider call. If using the ESP32 touchscreen, also configure Wi-Fi, backend URL, bearer token, TLS root CA, touch calibration, and verify exact board pin access.
- Try a small photo only if you intend to demonstrate optional image input. It is sent through the backend to each selected provider; avoid people or private details.
- If the live network/provider is unavailable, state that clearly. Do not present an offline preview as a live model response.

## Demo script

1. “This is an experimental monitoring prototype, not a food-safety test.”
2. In the web app, choose **Demo mode** and show that simulated readings produce a UI preview without network requests.
3. Switch to **Paste Arduino JSON** (or show the ESP32 touchscreen), select Chicken, then choose the configured AI provider.
4. Optionally add a photo and explain that it is resized and sent to the selected provider(s) through the backend.
5. Tap **Analyze**. For the comparison, choose **Compare all three**; each configured provider is asked in parallel. Show the explanation and note that consensus is not validation.
6. Show the digital wiring diagram and repository.

Keep the demo concise and avoid claiming that a model can determine whether meat is safe to eat.
