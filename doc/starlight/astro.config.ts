/*
 * SPDX-FileCopyrightText: 2026 Tom Hert <git@annsann.eu>
 * SPDX-FileCopyrightText: 2026 Lasse Rosenow <Lasse.Rosenow@haw-hamburg.de>
 * SPDX-FileCopyrightText: 2026 HAW Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

import { defineConfig } from "astro/config";
import starlight from "@astrojs/starlight";
import starlightImageZoom from "starlight-image-zoom";
import starlightSidebarTopics from "starlight-sidebar-topics";
import { markdownProcessor } from "./src/lib/markdown_processor.ts";
import { SOURCE_TREE_URL } from "./config.ts";

/**
 * Sidebar group with all pages of a directory in `doc/wiki_archive`.
 * Starlight looks up the directory by file path, not by URL. The path is
 * relative to `doc/starlight`, therefore it starts with `../`.
 */
const wikiArchiveSection = (label: string, directory: string) => ({
  label,
  collapsed: true,
  items: [{ autogenerate: { directory: `../wiki_archive/${directory}` } }],
});

// https://astro.build/config
export default defineConfig({
  site: "https://guide.riot-os.org",
  markdown: {
    processor: markdownProcessor,
  },
  integrations: [
    starlight({
      title: "RIOT Documentation",
      markdown: {
        // Board and CPU documentation is loaded from the doc*.md files in
        // the source tree. Starlight's Markdown plugins (asides, heading
        // links) are only applied to files in these directories.
        processedDirs: ["../guides", "../wiki_archive", "../../boards", "../../cpu"],
      },
      tableOfContents: { minHeadingLevel: 2, maxHeadingLevel: 3 },
      routeMiddleware: "./src/routeData.ts",
      head: [
        {
          tag: "link",
          attrs: {
            rel: "alternate",
            type: "application/rss+xml",
            title: "RIOT Changelog",
            href: "/changelog/rss.xml",
          },
        },
      ],
      social: [
        {
          icon: "github",
          label: "GitHub",
          href: "https://github.com/riot-os/riot",
        },
        {
          icon: "mastodon",
          label: "Mastodon",
          href: "https://floss.social/@RIOT_OS",
        },
        {
          icon: "blueSky",
          label: "Bluesky",
          href: "https://bsky.app/profile/riot-os.org",
        },
        {
          icon: "youtube",
          label: "YouTube",
          href: "https://www.youtube.com/c/RIOT-IoT",
        },
        {
          icon: "discourse",
          label: "Forum",
          href: "https://forum.riot-os.org",
        },
        {
          icon: "matrix",
          label: "Matrix",
          href: "https://matrix.to/#/#riot-os:matrix.org",
        },
      ],
      customCss: ["./src/styles/custom.css", "./src/fonts/font-face.css"],
      components: {
        PageTitle: "./src/components/PageTitle.astro",
      },
      logo: {
        src: "./src/assets/riot-logo.svg",
        replacesTitle: true,
      },
      plugins: [
        starlightImageZoom(),
        starlightSidebarTopics([
          {
            label: "Introduction",
            link: "/",
            id: "introduction",
            icon: "open-book",
            items: [
              {
                label: "Code of Conduct",
                collapsed: true,
                items: [
                  "general/code_of_conduct",
                  "general/code_of_conduct/faq",
                  "general/code_of_conduct/reporting",
                ],
              },
              {
                label: "RIOT in a Nutshell",
                items: [
                  { label: "Introduction", slug: "index" },
                  "general/structure",
                  "general/vision",
                ],
              },
              {
                label: "Getting Started",
                link: "/getting-started/installing/",
              },
              {
                label: "Supported Boards",
                link: "boards",
              },
              {
                label: "Supported CPUs",
                link: "cpus",
              },
              {
                label: "Changelog",
                link: "changelog",
              },
              {
                label: "External Documentation",
                items: [
                  {
                    label: "API Documentation",
                    link: "https://api.riot-os.org",
                    badge: { text: "Doxygen", variant: "note" },
                  },
                  {
                    label: "Rust Documentation",
                    link: "https://api.riot-os.org/rustdoc/latest/riot_doc_helpers/",
                    badge: { text: "Rustdoc", variant: "note" },
                  },
                ],
              },
            ],
          },

          {
            label: "Using RIOT",
            id: "using-riot",
            link: "/getting-started/installing/",
            icon: "seti:notebook",
            items: [
              {
                label: "Getting Started",
                items: [
                  "getting-started/install-wsl",
                  "getting-started/installing",
                  "getting-started/flashing",
                  "getting-started/building_example",
                  "getting-started/finding_modules",
                ],
              },
              {
                label: "Basics",
                items: [
                  "c_tutorials/create_project",
                  "c_tutorials/timers",
                  "c_tutorials/shell",
                  "c_tutorials/threads",
                  "c_tutorials/gpio",
                  "c_tutorials/saul",
                ],
              },
              {
                label: "Networking",
                items: [
                  "networking/gcoap",
                  {
                    label: "CoAP via unicoap",
                    items: [
                      "networking/unicoap/introduction",
                      "networking/unicoap/internals",
                      "networking/unicoap/pdu",
                      "networking/unicoap/resources-xfa",
                      "networking/unicoap/server",
                      "networking/unicoap/server-tutorial",
                      "networking/unicoap/message",
                      "networking/unicoap/message-example",
                    ]
                  },
                  "networking/rpl"
                ],
              },
              {
                label: "Advanced",
                items: [
                  "advanced_tutorials/creating_application",
                  "advanced_tutorials/unittests",
                  "advanced_tutorials/event_queue",
                ],
              },
              {
                label: "Other Languages",
                items: [
                  "cpp_tutorials/using_cpp",

                  "rust_tutorials/rust_in_riot",
                  "rust_tutorials/create_project",
                ],
              },
              {
                label: "Build System",
                items: [
                  "build-system/build_system",
                  "build-system/build_system_basics",
                  "build-system/kconfig",
                  "build-system/flashing",
                  "build-system/build-in-docker",
                  "build-system/build-in-nix",
                  "build-system/advanced_build_system_tricks",
                  "build-system/debugging_aids",
                  "build-system/static_analysis",
                  {
                    label: "Testbed support",
                    items: [
                      "build-system/testbed-support/iotlab",
                    ]
                  }
                ],
              },
              {
                label: "Board Specific",
                items: [
                  "board_specific/stm32",
                  "board_specific/io_mapping_and_shields",
                ],
              },
              {
                label: "Miscellaneous",
                items: [
                  "misc/emulators",
                  "misc/terminal_config",
                  "misc/openocd",
                  "misc/dev_best_practices",
                ],
              },
            ],
          },
          {
            label: "Developing RIOT",
            link: "/general/contributing/",
            icon: "seti:git",
            items: [
              {
                label: "Contributing",
                items: [
                  "general/contributing",
                  "c_tutorials/coding_conventions",
                  "cpp_tutorials/coding_conventions",
                  "general/governance",
                  "general/security",
                  "general/ai_policy",
                ],
              },
              {
                label: "New Features",
                items: [
                  "advanced_tutorials/creating_modules",
                  "advanced_tutorials/porting_cpus",
                  "advanced_tutorials/porting_boards",
                  "advanced_tutorials/porting_packages",
                  "advanced_tutorials/device_drivers",
                  "misc/how_to_doc",
                ],
              },
              {
                label: "Maintaining RIOT",
                items: [
                  "misc/ci",
                  "misc/release_cycle",
                  "misc/managing-a-release",
                ],
              },
              {
                label: "Wiki Archive",
                collapsed: true,
                items: [
                  "wiki_archive",
                  wikiArchiveSection("How-Tos", "howtos"),
                  wikiArchiveSection("Platforms", "platforms"),
                  wikiArchiveSection("Design Documents", "design"),
                  wikiArchiveSection("Community and Processes", "community"),
                  wikiArchiveSection("Meetings", "meetings"),
                  wikiArchiveSection("Releases", "releases"),
                ],
              },
            ],
          },
        ],
      {
        topics: {
          introduction: [
            "/cpus/**",
            "/boards/**",
            "/changelog/**",
            "/test/**"
          ],
        }
      }),
      ],
      editLink: {
        baseUrl: `${SOURCE_TREE_URL}/doc/guides`,
      },
    }),
  ],
  redirects: {
    "/misc/io_mapping_and_shields": "/board_specific/io_mapping_and_shields",
    "/c_tutorials/coap": "/networking/unicoap/introduction",
  },
  vite: {
    server: {
      fs: {
        allow: ["./", "../doxygen", "../../release-notes.txt", "../../boards"],
      },
    },
  },
});
