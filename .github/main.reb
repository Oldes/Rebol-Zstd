Rebol [
	purpose: "Specification for the Rebol-Zstd CI workflow"
]

name: "Rebol-Zstd CI"
nest: %Rebol-Zstd.nest
on: [
	push pull_request [branches: [main]]
]
jobs: [
	windows [runs-on: windows-2022 arch: [x64 x86 arm64]]
	linux   [arch: [x64 x86]]
	macos   [arch: [x64 arm64] if-rule: manual]
]
steps: [
	install "32bit gcc" [gcc-multilib g++-multilib] only linux
	cache  @zstd
	lib    "Static Zstd library @ARCH@" %cmake-zstd-@ARCH@
	build  "Rebol/Zstd extension @ARCH@" %zstd-@ARCH@.rebx %zstd-@OS@-@ARCH@.rebx
	test   %ci-test.r3 skip [windows-arm64 linux-x86]

	lib    "Shared Zstd library @ARCH@" %cmake-zstd-shared-@ARCH@
	build  "Rebol/Zstd shared extension @ARCH@" %zstd-shared-@ARCH@.rebx %zstd-shared-@OS@-@ARCH@.rebx
	test/shared %ci-test.r3 "--shared" skip [windows-arm64 linux-x86]

	upload %*.rebx* skip windows
	upload/as "unsigned" %*.rebx only windows id @upload-unsigned
	uses "Sign with SignPath" "signpath/github-action-submit-signing-request@v2" [
		api-token:                   "${{ secrets.SIGNPATH_API_TOKEN }}"
		organization-id:             "${{ vars.SIGNPATH_ORGANIZATION_ID }}"
		project-slug:                "${{ vars.SIGNPATH_PROJECT_SLUG }}"
		signing-policy-slug:         "test-signing"
		artifact-configuration-slug: "windows-rebx"
		github-artifact-id:          "${{ steps.upload-unsigned.outputs.artifact-id }}"
		wait-for-completion:         true
		output-artifact-directory:   "./signed"
	] only windows if "github.event_name != 'pull_request'"
	upload/as "signed" %./signed/*.rebx only windows if "github.event_name != 'pull_request'"
]
