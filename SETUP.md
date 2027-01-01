# Put CardCraft online (Vercel + Supabase)

The Supabase project `cardcraft` is already set up and `config.js` points to it.

1. In Supabase open **Authentication > Sign In / Providers > Email** and turn off **Confirm email** (or set up your own email sending first).
2. Upload everything in this folder to GitHub.
3. In Vercel choose **Add New > Project**, import the repository, framework **Other**, no build command, and deploy.
4. In Supabase open **Authentication > URL Configuration** and set **Site URL** to your Vercel address.

Reports about shared projects appear in **Table Editor > reports**. To remove a project, delete its row in **shared**.
To use your own database instead, run `supabase.sql` and edit `config.js`.
