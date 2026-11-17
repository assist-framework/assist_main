# Assist Main

Assist Main is the lightweight command-line runtime for ASSIST scenes. It loads a scene through the registered AST parser, creates the component graph and runs the central scheduler without starting the desktop interface.

## Typical use

Use Assist Main for unattended experiments, reproducible command-line runs, continuous integration and deployments where a graphical workspace is unnecessary.

```console
assist_main path/to/scene.ts
```

The executable also accepts runtime options such as `-plugin` to report loaded plugin groups and `-stop <milliseconds>` to request a bounded run.

## Execution model

The selected scene format is resolved through the AST parser registry. Loading replaces the current root context, instantiates the declared components and connections, then starts the Assist scheduler. Scientific behaviour remains supplied by the plugins installed in the workspace.

## License

This public ASSIST module is distributed under the MIT License. ASSIST is CNRS research software developed to accelerate scientific work and collaboration.
