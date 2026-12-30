# Security Considerations

This library processes user input events and profile files. It does not perform any privileged operations.

- Profile parsing is robust: malformed lines are skipped and reported; no exceptions are thrown on bad input.
- The library does not allocate unbounded memory; all containers are bounded by the number of actions and inputs.
- No secrets or sensitive data are ever logged or included in error messages.
