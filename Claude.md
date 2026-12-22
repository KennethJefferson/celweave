# CelWeave engineering

Keep the project local. Source, tests, generated builds and distribution belong under __solutions. Scope and verification records belong in __workflows.

The model owns animation and alpha composition. A document edit shares unchanged images with its history. Always use Cel::edit before changing pixels. Use the same Project::compose path for preview, export and tests. The single UI thread owns mutations.

Run the Release build and both CTest targets from README.md. Inspect studio.png, compact.png, grid.png and sheet.png in the build directory after the window checks. Package only the x64 app, examples and user guide. Keep the example artwork original and the application offline.
