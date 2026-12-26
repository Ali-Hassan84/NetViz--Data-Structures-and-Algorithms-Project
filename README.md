# NetViz Network Lab

Explore a network, compare routes and simulate outages on a global backbone, a campus fibre network or a hospital telemetry system. The [project folder](netviz/) contains the application, example datasets and tests.

![London to Singapore on the global backbone](netviz/docs/backbone.png)

## Run the project

From the repository root, use a C++17 compiler and Make. The reports and tests run without a display or Raylib.

```sh
cd netviz
make demo
make test
```

For the graphical app, install Raylib and run `make run` from the same folder. See the [project guide](netviz/README.md) for platform instructions, controls and the dataset format.

## Explore the code

* [Algorithm and data structure map](netviz/docs/code_map.md)
* [DSA viva guide with 101 questions and answers](netviz/docs/dsa_viva.md)
* [Offline quiz](netviz/docs/dsa_viva.html) · Open the HTML file locally in a browser.
