# Platform Libraries

The platform and third-party library files are not committed directly to this repository.

## Download and Restore

1. Open the repository's **Releases** page.
2. Download the library archive provided with the corresponding release.
3. Extract the archive into the project root directory.
4. Confirm that the restored directory structure contains:

```text
libraries/
├── infineon_libraries/
├── zf_common/
├── zf_driver/
├── zf_device/
├── zf_components/
└── doc/
```

The project cannot be compiled until these libraries have been restored.

The library archive is distributed separately because it is large and contains upstream platform code. Review the licenses and usage terms included with the original libraries before redistribution.
