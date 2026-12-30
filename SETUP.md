# Put CardCraft online (Cloudflare)

The database `cardcraft` already exists in your Cloudflare account, with its tables. You only need to publish the Worker.

1. Upload **everything in this folder** to your GitHub repository (keep the folders).
2. In the Cloudflare dashboard open **Workers & Pages**, create an application and **import your repository**.
3. Keep the name `cardcraft`, leave the build command empty, use `npx wrangler deploy` as the deploy command, and deploy.
4. Open the address Cloudflare gives you (ending in `.workers.dev`), then **Sign in / Sign up**.

Using a computer terminal instead: `npx wrangler login`, then `npx wrangler deploy` in this folder.

## Good to know
- Passwords are stored only as salted hashes. There is **no password reset or email check** yet.
- Projects over about 1.8 MB stay in the browser only.
- If you use a different database, change `database_id` in `wrangler.toml` and run `schema.sql` on it.
- GitHub Pages can't run the accounts; use the Cloudflare address.
