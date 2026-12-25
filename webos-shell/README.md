# Browser desktop

The React and TypeScript desktop wraps the [local dashboard](../dashboard/README.md) in a managed window. **OS Simulator** opens automatically. The Dock can bring it forward after you open another app.

## Development

From this directory, run **npm ci** and **npm run dev**. Start the dashboard separately to run simulations. Use **npm run build** for type checking and a production bundle, and **npm test** for the desktop suite.

## Optional Linux guest

The Alpine guest in the upstream desktop is independent of the C++ simulator. Generate the guest locally with Docker supporting linux/386, Git, Python 3 with venv, and the zstd CLI. From this directory on Linux with the desktop dependencies installed, run the following commands.

    bash scripts/vm/build.sh
    node scripts/vm/build-state.mjs
    npm run build

Restart the dev server or preview after generating the image. The guest tools and firmware carry their respective upstream licenses.

## Credits

Adapted from [webOS by aod_jo](https://github.com/aodjo/webOS). See its [MIT terms and copyright notice](LICENSE).
