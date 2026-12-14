# Security Notes and Limitations

This project is an educational gym-management application. It demonstrates password hashing, input validation, and safer local-file handling, but it is not a production-ready system for storing real customer information.

## Protections currently implemented

- Administrator passwords are stored as salted PBKDF2-HMAC-SHA256 hashes (210,000 iterations), rather than as plaintext.
- The application validates versioned data-file headers and records before loading them.
- Coordinated data updates use a recovery journal, and backup/restore validates the archive before replacing live data.
- The member portal asks for a Member ID and registered phone number.

## Important limitations

- **Member portal authentication is weak.** A Member ID and phone number are identifiers, not a secret credential. Anyone who knows both may be able to access that member's portal. Do not treat this as secure account authentication.
- **Local data files are not encrypted at rest.** Member details and payment/workout records are stored in local binary files. A person with access to the computer or its data directory may be able to inspect or copy them.
- **Backups contain application data.** Protect backup files with the same care as the original data directory.
- **Local password hashing does not secure a compromised computer.** Operating-system access controls and safe device administration are still required.
- **The current design is a single-computer local application.** It does not provide server-side authorization, encrypted network transport, centralized audit logging, or multi-user access controls.

## Safe use for coursework and demonstrations

- Use fictional member names, phone numbers, and addresses in screenshots, demos, and test data.
- Do not commit real database files, password files, exported reports, or backups to the repository.
- Keep the project and its backups in a directory accessible only to the intended operating-system user.
- Do not use this project to store real customer or payment information without a security redesign and review.

## Recommended future improvements

1. Replace Member ID + phone verification with a member-selected password or PIN stored using a password-hashing scheme.
2. Add rate limiting and lockout/backoff for repeated failed login attempts.
3. Define a portable, versioned serialization format instead of relying on raw C structure layouts across compiler/platform boundaries.
4. Consider encryption at rest and a managed key-protection strategy if real personal data ever becomes a requirement.
5. Add a documented data-retention and secure-backup policy.
